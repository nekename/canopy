// HID devices that programs provide, see vhid.h. FreeBSD's drivers attach to them as to those on USB.
#include <sys/param.h>
#include <sys/bus.h>
#include <sys/conf.h>
#include <sys/fcntl.h>
#include <sys/poll.h>
#include <sys/queue.h>
#include <sys/selinfo.h>
#include <sys/sx.h>
#include <sys/uio.h>
#include <dev/evdev/input.h>
#include <dev/hid/hid.h>
#include <shared.h>
#include "hid_if.h"
#include "vhid.h"

struct pd_fbsd_driver *pd_fbsd_driver_record(void);

#define MAX_QUEUED 32 // more reports for the device than that are dropped

struct report {
	STAILQ_ENTRY(report) next;
	int size;
	uint8_t data[1 + VHID_MAX_REPORT];
};

struct vhid {
	device_t dev;
	struct hid_device_info info;
	void *descriptor;
	struct sx lock; // held while the drivers handle input
	hid_intr_t *handler;
	void *context;
	bool started;
	struct mtx queue_lock; // for what follows
	bool created;
	STAILQ_HEAD(, report) queue;
	int queued;
	struct selinfo readers;
};

static struct vhid *
get(device_t dev)
{
	return (*(struct vhid **)device_get_softc(dev));
}

static void
vhid_intr_setup(device_t dev, device_t child, hid_intr_t handler, void *context, struct hid_rdesc_info *sizes)
{
	struct vhid *vhid = get(dev);

	if (handler == NULL) // for polling
		return;
	vhid->handler = handler;
	vhid->context = context;
	sizes->rdsize = sizes->isize;
	sizes->wrsize = sizes->osize;
	sizes->grsize = sizes->srsize = MAX(sizes->osize, sizes->fsize);
}

static void
vhid_intr_unsetup(device_t dev, device_t child)
{
}

static int
start(device_t dev, bool started)
{
	struct vhid *vhid = get(dev);

	sx_xlock(&vhid->lock);
	vhid->started = started;
	sx_xunlock(&vhid->lock);
	return (0);
}

static int
vhid_intr_start(device_t dev, device_t child)
{
	return (start(dev, true));
}

static int
vhid_intr_stop(device_t dev, device_t child)
{
	return (start(dev, false));
}

static void
vhid_intr_poll(device_t dev, device_t child)
{
}

static int
vhid_get_rdesc(device_t dev, device_t child, void *data, hid_size_t size)
{
	struct vhid *vhid = get(dev);

	if (size > vhid->info.rdescsize)
		return (EINVAL);
	memcpy(data, vhid->descriptor, size);
	return (0);
}

// Does not wait for the program, as drivers call this with locks held.
static int
vhid_set_report(device_t dev, device_t child, const void *data, hid_size_t size, uint8_t type, uint8_t id)
{
	struct vhid *vhid = get(dev);
	struct report *report;

	if (size > VHID_MAX_REPORT)
		return (EMSGSIZE);
	if ((report = malloc(sizeof(*report), M_TEMP, M_NOWAIT)) == NULL)
		return (ENOMEM);
	report->size = 1 + size;
	report->data[0] = type;
	memcpy(report->data + 1, data, size);
	mtx_lock(&vhid->queue_lock);
	if (vhid->queued == MAX_QUEUED) {
		mtx_unlock(&vhid->queue_lock);
		free(report, M_TEMP);
		return (ENOBUFS);
	}
	vhid->queued++;
	STAILQ_INSERT_TAIL(&vhid->queue, report, next);
	mtx_unlock(&vhid->queue_lock);
	selwakeup(&vhid->readers);
	return (0);
}

static int
vhid_write_report(device_t dev, device_t child, const void *data, hid_size_t size)
{
	return (vhid_set_report(dev, child, data, size, HID_OUTPUT_REPORT, 0));
}

static int
vhid_set_idle(device_t dev, device_t child, uint16_t duration, uint8_t id)
{
	return (0);
}

static int
vhid_set_protocol(device_t dev, device_t child, uint16_t protocol)
{
	return (0);
}

// Reading reports that the device does not send by itself is not supported.
static device_method_t vhid_methods[] = {
	DEVMETHOD(hid_intr_setup, vhid_intr_setup),
	DEVMETHOD(hid_intr_unsetup, vhid_intr_unsetup),
	DEVMETHOD(hid_intr_start, vhid_intr_start),
	DEVMETHOD(hid_intr_stop, vhid_intr_stop),
	DEVMETHOD(hid_intr_poll, vhid_intr_poll),
	DEVMETHOD(hid_get_rdesc, vhid_get_rdesc),
	DEVMETHOD(hid_write, vhid_write_report),
	DEVMETHOD(hid_set_report, vhid_set_report),
	DEVMETHOD(hid_set_idle, vhid_set_idle),
	DEVMETHOD(hid_set_protocol, vhid_set_protocol),
	DEVMETHOD_END
};
// FreeBSD has a driver of this name for the virtual devices of Hyper-V, so its bus for HID devices knows it.
static driver_t vhid_driver = { "hvhid", vhid_methods, sizeof(struct vhid *) };

static void
vhid_close(void *data)
{
	struct vhid *vhid = data;
	struct report *report;

	if (vhid->dev != NULL) {
		mtx_lock(&Giant);
		device_delete_children(vhid->dev);
		(device_delete_child)(NULL, vhid->dev); // the layer's, as it is on no bus that has to know
		mtx_unlock(&Giant);
	}
	while ((report = STAILQ_FIRST(&vhid->queue)) != NULL) {
		STAILQ_REMOVE_HEAD(&vhid->queue, next);
		free(report, M_TEMP);
	}
	free(vhid->descriptor, M_TEMP);
	mtx_destroy(&vhid->queue_lock);
	sx_destroy(&vhid->lock);
	free(vhid, M_TEMP);
}

static int
vhid_open(struct cdev *dev, int flags, int type, struct thread *td)
{
	struct vhid *vhid = malloc(sizeof(*vhid), M_TEMP, M_WAITOK | M_ZERO);

	sx_init(&vhid->lock, "vhid");
	mtx_init(&vhid->queue_lock, "vhid reports", NULL, MTX_DEF);
	STAILQ_INIT(&vhid->queue);
	devfs_set_cdevpriv(vhid, vhid_close);
	return (0);
}

static int
create(struct vhid *vhid, const struct vhid_create *args)
{
	void *descriptor;
	device_t child;
	bool created;
	int error;

	if (args->size == 0 || args->size > VHID_MAX_DESCRIPTOR)
		return (EINVAL);
	descriptor = malloc(args->size, M_TEMP, M_WAITOK);
	if ((error = copyin((const void *)args->descriptor, descriptor, args->size)) != 0) {
		free(descriptor, M_TEMP);
		return (error);
	}
	mtx_lock(&vhid->queue_lock);
	created = vhid->created;
	vhid->created = true;
	mtx_unlock(&vhid->queue_lock);
	if (created) {
		free(descriptor, M_TEMP);
		return (EBUSY);
	}
	vhid->descriptor = descriptor;
	vhid->info.idBus = BUS_BLUETOOTH;
	vhid->info.idVendor = args->vendor;
	vhid->info.idProduct = args->product;
	vhid->info.idVersion = args->version;
	vhid->info.rdescsize = args->size;
	strlcpy(vhid->info.name, args->name, MIN(sizeof(vhid->info.name), sizeof(args->name)));
	strlcpy(vhid->info.serial, args->serial, MIN(sizeof(vhid->info.serial), sizeof(args->serial)));

	mtx_lock(&Giant);
	vhid->dev = device_add_child(NULL, NULL, 0);
	vhid->dev->root = vhid->dev;
	vhid->dev->pd_driver = pd_fbsd_driver_record(); // which the layer only knows by itself while it looks for devices
	strlcpy(vhid->dev->device_name, vhid_driver.name, sizeof(vhid->dev->device_name));
	device_set_driver(vhid->dev, &vhid_driver);
	*(struct vhid **)device_get_softc(vhid->dev) = vhid;
	child = device_add_child(vhid->dev, "hidbus", DEVICE_UNIT_ANY);
	device_set_ivars(child, &vhid->info);
	bus_attach_children(vhid->dev);
	error = device_is_attached(child) ? 0 : ENXIO;
	mtx_unlock(&Giant);
	return (error);
}

static int
vhid_ioctl(struct cdev *dev, u_long command, caddr_t data, int flags, struct thread *td)
{
	struct vhid_create *args = (struct vhid_create *)data;

	if (command != VHID_CREATE)
		return (ENOTTY);
	args->name[sizeof(args->name) - 1] = args->serial[sizeof(args->serial) - 1] = '\0';
	return (create(dev->si_private, args));
}

static int
vhid_read(struct cdev *dev, struct uio *uio, int flags)
{
	struct vhid *vhid = dev->si_private;
	struct report *report;
	int error;

	mtx_lock(&vhid->queue_lock);
	if ((report = STAILQ_FIRST(&vhid->queue)) != NULL) {
		STAILQ_REMOVE_HEAD(&vhid->queue, next);
		vhid->queued--;
	}
	mtx_unlock(&vhid->queue_lock);
	if (report == NULL)
		return (EWOULDBLOCK);
	error = uiomove(report->data, MIN(report->size, uio->uio_resid), uio);
	free(report, M_TEMP);
	return (error);
}

static int
vhid_write(struct cdev *dev, struct uio *uio, int flags)
{
	struct vhid *vhid = dev->si_private;
	int size = uio->uio_resid, error;
	void *data;

	if (size <= 0 || size > VHID_MAX_REPORT)
		return (EINVAL);
	data = malloc(size, M_TEMP, M_WAITOK);
	if ((error = uiomove(data, size, uio)) == 0) {
		sx_xlock(&vhid->lock);
		if (vhid->started)
			vhid->handler(vhid->context, data, size);
		sx_xunlock(&vhid->lock);
	}
	free(data, M_TEMP);
	return (error);
}

static int
vhid_poll(struct cdev *dev, int events, struct thread *td)
{
	struct vhid *vhid = dev->si_private;
	int ready = events & (POLLOUT | POLLWRNORM);

	mtx_lock(&vhid->queue_lock);
	if (!STAILQ_EMPTY(&vhid->queue))
		ready |= events & (POLLIN | POLLRDNORM);
	else if (events & (POLLIN | POLLRDNORM))
		selrecord(td, &vhid->readers);
	mtx_unlock(&vhid->queue_lock);
	return (ready);
}

static struct cdevsw vhid_cdevsw = {
	.d_version = D_VERSION,
	.d_open = vhid_open,
	.d_read = vhid_read,
	.d_write = vhid_write,
	.d_ioctl = vhid_ioctl,
	.d_poll = vhid_poll,
	.d_name = "vhid",
};

static void
vhid_init(void *unused)
{
	make_dev(&vhid_cdevsw, 0, UID_ROOT, GID_WHEEL, 0600, "vhid");
}
SYSINIT(vhid, SI_SUB_DRIVERS, SI_ORDER_ANY, vhid_init, NULL);
