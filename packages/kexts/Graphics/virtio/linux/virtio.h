// Linux's virtio interface as its graphics driver uses it, on FreeBSD's virtio bus. Written from the driver's calls,
// as Linux's headers are under the GPL.
#pragma once

#include <linux/device.h>
#include <linux/scatterlist.h>
#include <linux/types.h>
#include "bus.h"

struct irq_affinity;
struct virtio_device;

struct virtqueue {
	struct virtio_device *vdev;
	unsigned int num_free;
	void (*callback)(struct virtqueue *);
	void *queue;
};

struct virtqueue_info {
	const char *name;
	void (*callback)(struct virtqueue *);
};

struct virtio_config_ops {
	void (*del_vqs)(struct virtio_device *);
};

struct virtio_device {
	struct device dev;
	const struct virtio_config_ops *config;
	void *priv;
	void *bus;
	struct virtqueue vqs[2];
};

struct virtio_device_id {
	u32 device, vendor;
};
#define VIRTIO_DEV_ANY_ID 0xffffffff

struct virtio_driver {
	struct {
		const char *name;
	} driver;
	const struct virtio_device_id *id_table;
	const unsigned int *feature_table;
	unsigned int feature_table_size;
	int (*probe)(struct virtio_device *);
	void (*remove)(struct virtio_device *);
	void (*config_changed)(struct virtio_device *);
};
#define module_virtio_driver(driver) struct virtio_driver *const linux_virtio_driver = &(driver)

int virtqueue_add_sgs(struct virtqueue *vq, struct scatterlist *sgs[], unsigned int readable, unsigned int writable,
    void *data, gfp_t gfp);
void *virtqueue_get_buf(struct virtqueue *vq, unsigned int *length);
void virtqueue_disable_cb(struct virtqueue *vq);
bool virtqueue_enable_cb(struct virtqueue *vq);
bool virtqueue_kick_prepare(struct virtqueue *vq);

// Not a function of its own, as FreeBSD has one of the same name.
static inline bool
virtqueue_notify(struct virtqueue *vq)
{
	bus_queue_notify(vq->queue);
	return true;
}

void virtio_reset_device(struct virtio_device *vdev);
