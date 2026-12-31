#pragma once

#include <linux/virtio.h>
#include "bus.h"

#define VIRTIO_F_VERSION_1 32

struct virtio_shm_region {
	u64 addr, len;
};

static inline bool
virtio_has_feature(const struct virtio_device *vdev, unsigned int bit)
{
	return bus_has_feature(vdev->bus, bit);
}

// The device gets physical addresses, as the feature that would change this is never negotiated.
static inline bool
virtio_has_dma_quirk(const struct virtio_device *vdev)
{
	return true;
}

// Only the part of the driver that is under the GPL uses memory of the host.
static inline bool
virtio_get_shm_region(struct virtio_device *vdev, struct virtio_shm_region *region, u8 id)
{
	return false;
}

int virtio_find_vqs(struct virtio_device *vdev, unsigned int count, struct virtqueue *vqs[],
    struct virtqueue_info info[], struct irq_affinity *affinity);
void virtio_device_ready(struct virtio_device *vdev);

#define virtio_cread_le(vdev, type, field, value) \
	bus_read_config((vdev)->bus, offsetof(type, field), value, sizeof(*(value)))
#define virtio_cwrite_le(vdev, type, field, value) \
	bus_write_config((vdev)->bus, offsetof(type, field), value, sizeof(*(value)))
