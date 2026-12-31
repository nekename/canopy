// The FreeBSD side: a driver on the virtio bus that gives its device to Linux's.
#include <sys/param.h>
#include <sys/sglist.h>
#include <shared.h>
#include <dev/virtio/virtio.h>
#include <dev/virtio/virtqueue.h>
#include "virtio_if.h"

#include "bus.h"

#define MAX_SEGMENTS 256

// The features that Linux's driver can use, from its table: 3D, EDID, UUIDs, blobs and contexts
#define FEATURES (0x1f | VIRTIO_RING_F_INDIRECT_DESC)

int pd_drm_vsnprintf(char *, size_t, const char *, va_list);
extern int (*pd_driver_vsnprintf)(char *, size_t, const char *, va_list);

struct softc {
	void *linux_device;
};

static int
gpu_probe(device_t dev)
{
	if (virtio_get_device_type(dev) != VIRTIO_ID_GPU)
		return (ENXIO);
	device_set_desc(dev, "virtio-gpu");
	return (BUS_PROBE_DEFAULT);
}

static int
gpu_attach(device_t dev)
{
	struct softc *sc = device_get_softc(dev);
	int error;

	virtio_negotiate_features(dev, FEATURES);
	error = virtio_finalize_features(dev);
	if (error != 0)
		return (error);
	return (linux_virtio_attach(dev, device_get_parent(dev), &sc->linux_device));
}

static int
gpu_config_change(device_t dev)
{
	struct softc *sc = device_get_softc(dev);

	if (sc->linux_device != NULL)
		linux_virtio_config_changed(sc->linux_device);
	return (0);
}

static device_method_t gpu_methods[] = {
	DEVMETHOD(device_probe, gpu_probe),
	DEVMETHOD(device_attach, gpu_attach),
	DEVMETHOD(virtio_config_change, gpu_config_change),
	DEVMETHOD_END
};
static driver_t gpu_driver = { "virtio_gpu", gpu_methods, sizeof(struct softc) };

int
bus_has_feature(void *bus, unsigned int bit)
{
	return (virtio_with_feature(bus, 1ULL << bit));
}

void
bus_read_config(void *bus, unsigned int offset, void *data, int size)
{
	virtio_read_device_config(bus, offset, data, size);
}

void
bus_write_config(void *bus, unsigned int offset, const void *data, int size)
{
	virtio_write_device_config(bus, offset, data, size);
}

int
bus_create_queues(void *bus, int count, const char *const names[], void *const args[], void *queues[])
{
	struct vq_alloc_info info[4];

	if (count > nitems(info))
		return (EINVAL);
	for (int i = 0; i < count; i++)
		VQ_ALLOC_INFO_INIT(&info[i], MAX_SEGMENTS, linux_virtio_interrupt, args[i],
		    (struct virtqueue **)&queues[i], "%s", names[i]);
	return (virtio_alloc_virtqueues(bus, count, info));
}

void
bus_start(void *bus)
{
	virtio_setup_intr(bus, INTR_TYPE_NET);
	virtio_reinit_complete(bus);
}

int
bus_queue_add(void *queue, void *cookie, const struct virtio_segment *segments, int readable, int writable)
{
	struct sglist_seg segs[MAX_SEGMENTS];
	struct sglist list;

	if (readable + writable > MAX_SEGMENTS)
		return (EMSGSIZE);
	for (int i = 0; i < readable + writable; i++) {
		segs[i].ss_paddr = segments[i].address;
		segs[i].ss_len = segments[i].length;
	}
	sglist_init(&list, MAX_SEGMENTS, segs);
	list.sg_nseg = readable + writable;
	return (virtqueue_enqueue(queue, cookie, &list, readable, writable));
}

void *
bus_queue_remove(void *queue, uint32_t *length)
{
	return (virtqueue_dequeue(queue, length));
}

int
bus_queue_free(void *queue)
{
	return (virtqueue_nfree(queue));
}

void
bus_queue_notify(void *queue)
{
	virtqueue_notify(queue);
}

void
bus_queue_disable(void *queue)
{
	virtqueue_disable_intr(queue);
}

int
bus_queue_enable(void *queue)
{
	return (virtqueue_enable_intr(queue));
}

extern driver_t *DRIVER_MODULE_NAME(virtio_pci_modern, pci);

HAIKU_FBSD_DRIVERS_GLUE(VirtIOGPU);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);

// The layer calls this for each device on a bus that a driver provides.
driver_t *
__haiku_select_miibus_driver(device_t dev)
{
	driver_t *drivers[] = { &gpu_driver, NULL };

	return (__haiku_probe_drivers(dev, drivers));
}

int
HAIKU_CHECK_DISABLE_INTERRUPTS(device_t dev)
{
	return (1);
}

void
HAIKU_REENABLE_INTERRUPTS(device_t dev)
{
}

void
__haiku_init_hardware(void)
{
	driver_t *drivers[] = { DRIVER_MODULE_NAME(virtio_pci_modern, pci), NULL };

	pd_driver_vsnprintf = pd_drm_vsnprintf;
	_fbsd_init_hardware_pci(drivers);
}

// The layer expects these of network drivers.
void pdos_net_input(void *ifp, const void *frame, size_t size) { }
void pdos_net_input_chain(void *ifp, void *mbuf) { }
void pdos_net_link(void *ifp, int up, uint64_t rate) { }
