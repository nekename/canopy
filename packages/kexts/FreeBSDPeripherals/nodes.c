// Device nodes for input, sound and USB devices. Other drivers' character devices exist only as objects for them to hold on to.
#include <sys/param.h>
#include <sys/conf.h>
#include <sys/fcntl.h>
#include <sys/poll.h>
#include <sys/selinfo.h>
#include <sys/uio.h>
#include <shared.h>
#include "nodes.h"

static struct cdev *nodes[NODES];
static struct mtx nodes_lock; // for this, for lists of files and for counting who uses a device or file
static int files_open;

static void
nodes_init(void *unused)
{
	mtx_init(&nodes_lock, "device nodes", NULL, MTX_DEF);
}
// Before the drivers, some of which create nodes when they start
SYSINIT(nodes, SI_SUB_LOCK, SI_ORDER_ANY, nodes_init, NULL);

static bool
is_input(struct cdev *dev)
{
	return (strncmp(dev->si_name, "input/", 6) == 0);
}

// The names of those that programs may open start with one of these.
static bool
has_node(struct cdev *dev)
{
	static const char *const names[] = { "dsp", "hidraw", "input/", "midi", "mixer", "sndstat", "u2f/", "uinput",
	    "umidi", "usb", "vhid" };

	for (int i = 0; i < nitems(names); i++) {
		if (strncmp(dev->si_name, names[i], strlen(names[i])) == 0)
			return (true);
	}
	return (false);
}

static int
add_device(struct make_dev_args *args, struct cdev **result, const char *format, va_list ap)
{
	struct cdev *dev = malloc(sizeof(struct cdev), M_TEMP, M_WAITOK | M_ZERO);
	int free_node = -1;

	dev->si_devsw = args->mda_devsw;
	dev->si_drv1 = args->mda_si_drv1;
	dev->si_drv2 = args->mda_si_drv2;
	dev->si_node = -1;
	LIST_INIT(&dev->si_files);
	vsnprintf(dev->si_name, sizeof(dev->si_name), format, ap);

	if (has_node(dev)) {
		mtx_lock(&nodes_lock);
		for (int i = NODES - 1; i >= 0; i--) {
			if (nodes[i] == NULL)
				free_node = i;
			else if (!nodes[i]->si_gone && strcmp(nodes[i]->si_name, dev->si_name) == 0) {
				mtx_unlock(&nodes_lock);
				free(dev, M_TEMP);
				return (EEXIST);
			}
		}
		if (free_node == -1) {
			mtx_unlock(&nodes_lock);
			free(dev, M_TEMP);
			return (ENOMEM);
		}
		dev->si_node = free_node;
		nodes[free_node] = dev;
		*result = dev;
		mtx_unlock(&nodes_lock);
		node_publish(free_node, dev->si_name, args->mda_uid, args->mda_gid, args->mda_mode);
	}
	*result = dev;
	return (0);
}

int
make_dev_s(struct make_dev_args *args, struct cdev **result, const char *format, ...)
{
	va_list ap;
	int error;

	va_start(ap, format);
	error = add_device(args, result, format, ap);
	va_end(ap);
	return (error);
}

struct cdev *
make_dev(struct cdevsw *devsw, int unit, int uid, int gid, int mode, const char *format, ...)
{
	struct make_dev_args args = { .mda_devsw = devsw, .mda_uid = uid, .mda_gid = gid, .mda_mode = mode };
	struct cdev *dev = NULL;
	va_list ap;

	va_start(ap, format);
	add_device(&args, &dev, format, ap);
	va_end(ap);
	return (dev);
}

// No driver needs what FreeBSD returns.
struct cdev *
make_dev_alias(struct cdev *dev, const char *format, ...)
{
	char name[sizeof(dev->si_name)];
	va_list ap;

	if (dev == NULL || dev->si_node == -1)
		return (NULL);
	va_start(ap, format);
	vsnprintf(name, sizeof(name), format, ap);
	va_end(ap);
	node_alias(dev->si_node, name);
	return (NULL);
}

static void
release(struct cdev *used)
{
	mtx_lock(&nodes_lock);
	if (--used->si_users == 0)
		wakeup(used);
	mtx_unlock(&nodes_lock);
}

static void
wait_for_users(struct cdev *used)
{
	while (used->si_users != 0)
		msleep(used, &nodes_lock, 0, "devdrn", 0);
}

static void
close_file(struct cdev *file)
{
	if (file->si_destructor != NULL)
		file->si_destructor(file->si_private);
	if (is_input(file))
		atomic_add_int(&files_open, -1);
}

// Makes the name available again. What programs have open stays so until the device is destroyed.
void
delist_dev(struct cdev *dev)
{
	bool listed;

	mtx_lock(&nodes_lock);
	listed = dev->si_node != -1 && !dev->si_gone;
	dev->si_gone = true;
	mtx_unlock(&nodes_lock);
	if (listed)
		node_unpublish(dev->si_node);
}

// Closes what programs have open, like FreeBSD's version. Their later calls fail.
void
destroy_dev(struct cdev *dev)
{
	struct cdev *file;

	delist_dev(dev);
	if (dev->si_node != -1) {
		mtx_lock(&nodes_lock);
		wait_for_users(dev);
		while ((file = LIST_FIRST(&dev->si_files)) != NULL) {
			file->si_gone = true;
			wait_for_users(file);
			LIST_REMOVE(file, si_link);
			mtx_unlock(&nodes_lock);
			close_file(file);
			mtx_lock(&nodes_lock);
			file->si_device = NULL;
			wakeup(file);
		}
		nodes[dev->si_node] = NULL;
		mtx_unlock(&nodes_lock);
	}
	free(dev, M_TEMP);
}

// Drivers are called without the lock, as they have locks of their own, which they may also hold while they create and
// destroy devices.
int
node_open(int node, int flags, struct cdev **result)
{
	struct cdev *dev, *file = malloc(sizeof(*file), M_TEMP, M_WAITOK);
	struct thread td = { .td_proc = &(struct proc){} };
	int error;

	mtx_lock(&nodes_lock);
	if ((dev = nodes[node]) == NULL || dev->si_gone) {
		mtx_unlock(&nodes_lock);
		free(file, M_TEMP);
		return (ENXIO);
	}
	dev->si_users++;
	*file = *dev;
	mtx_unlock(&nodes_lock);
	file->si_users = 0;
	file->si_device = dev;
	error = dev->si_devsw->d_open == NULL ? 0 : dev->si_devsw->d_open(file, flags | O_NONBLOCK, 0, &td);
	if (error == 0) {
		if (is_input(dev))
			atomic_add_int(&files_open, 1);
		mtx_lock(&nodes_lock);
		LIST_INSERT_HEAD(&dev->si_files, file, si_link);
		mtx_unlock(&nodes_lock);
		*result = file;
	} else
		free(file, M_TEMP);
	release(dev);
	return (error);
}

void
node_close(struct cdev *file)
{
	struct cdev *dev = file->si_device;

	mtx_lock(&nodes_lock);
	if (!file->si_gone) {
		dev->si_users++;
		LIST_REMOVE(file, si_link);
		mtx_unlock(&nodes_lock);
		close_file(file);
		release(dev);
	} else {
		// destroy_dev closes it.
		while (file->si_device != NULL)
			msleep(file, &nodes_lock, 0, "devcls", 0);
		mtx_unlock(&nodes_lock);
	}
	free(file, M_TEMP);
}

static bool
enter(struct cdev *file)
{
	bool there;

	mtx_lock(&nodes_lock);
	if ((there = !file->si_gone))
		file->si_users++;
	mtx_unlock(&nodes_lock);
	return (there);
}

static int
leave(struct cdev *file, int result)
{
	release(file);
	return (result);
}

// Never waits for data. The other side does, as sleeps here cannot be interrupted.
int
node_transfer(struct cdev *file, void *xnu_uio, long size, int write)
{
	struct uio uio = { .uio_resid = size, .uio_rw = write ? UIO_WRITE : UIO_READ, .uio_xnu = xnu_uio };
	d_read_t *transfer;

	if (!enter(file))
		return (ENODEV);
	transfer = write ? file->si_devsw->d_write : file->si_devsw->d_read;
	return (leave(file, transfer == NULL ? ENODEV : transfer(file, &uio, O_NONBLOCK)));
}

int
uiomove(void *data, int size, struct uio *uio)
{
	int error = node_move(data, size, uio->uio_xnu);

	if (error == 0)
		uio->uio_resid -= size;
	return (error);
}

int
node_ioctl(struct cdev *file, unsigned long command, void *data, int flags, int *result)
{
	struct thread td = {};
	int error;

	if (!enter(file))
		return (ENODEV);
	error = leave(file, file->si_devsw->d_ioctl == NULL ? ENOTTY :
	    file->si_devsw->d_ioctl(file, command, data, flags, &td));
	*result = td.td_retval[0];
	return (error);
}

// A device that is gone is ready, so that programs find out.
int
node_poll(struct cdev *file, int number, int write)
{
	struct thread td = { .td_file = number };

	// Input devices always take output.
	if ((write && is_input(file)) || file->si_devsw->d_poll == NULL || !enter(file))
		return (1);
	return (leave(file, file->si_devsw->d_poll(file, write ? POLLOUT : POLLIN, &td) != 0));
}

void
selrecord(struct thread *td, struct selinfo *info)
{
	info->si_file = td->td_file;
}

void
selwakeup(struct selinfo *info)
{
	node_wakeup(info->si_file);
}

bool
nodes_open(void)
{
	return (files_open != 0);
}

// kqueue works through select.
void
knlist_init_mtx(struct knlist *list, struct mtx *lock)
{
}

void
knlist_init(struct knlist *list, void *lock, void (*acquire)(void *), void (*release)(void *),
    void (*assert)(void *, int))
{
}

void
knlist_destroy(struct knlist *list)
{
}

void
knlist_cleardel(struct knlist *list, struct thread *td, int locked, int kill)
{
}

void
knlist_add(struct knlist *list, struct knote *note, int locked)
{
}

void
knlist_remove(struct knlist *list, struct knote *note, int locked)
{
}

void
knote(struct knlist *list, long hint, int flags)
{
}

int
knote_triv_copy(struct knote *note, struct proc *proc)
{
	return (0);
}

// Readers of lists that change only while no one reads them
static int readers;

void
epoch_enter(void)
{
	atomic_add_int(&readers, 1);
}

void
epoch_exit(void)
{
	atomic_add_int(&readers, -1);
}

void
epoch_wait(void)
{
	while (atomic_load_acq_int(&readers) != 0)
		pause("epoch", 1);
}

// As FreeBSD's sysctls do, with which programs find out which device a node belongs to
void
compat_describe(device_t dev)
{
	device_t parent = device_get_parent(dev);
	bus_child_location_t *describe = (bus_child_location_t *)compat_method(parent, ID_bus_child_location, NULL);
	struct sbuf *location = sbuf_new_auto();
	char unit[12];

	snprintf(unit, sizeof(unit), "%d", device_get_unit(dev));
	compat_forget(dev); // if an earlier attempt to attach it failed
	node_introduce(dev->driver, &node_devices, device_get_name(dev));
	node_introduce(dev, dev->driver, unit);
	node_describe(dev, "%desc", device_get_desc(dev) == NULL ? "" : device_get_desc(dev), 0);
	node_describe(dev, "%parent", device_get_nameunit(parent), 0);
	if (describe != NULL)
		describe(parent, dev, location);
	sbuf_finish(location);
	node_describe(dev, "%location", sbuf_data(location), 0);
	sbuf_delete(location);
}

void
compat_forget(device_t dev)
{
	node_forget(dev);
}
