// Where Linux's virtio driver meets FreeBSD's virtio bus. Both sides include this, so it uses only basic types.
#pragma once

#include <sys/types.h>

struct virtio_segment {
	uint64_t address;
	size_t length;
};

// Called by the Linux side
int bus_has_feature(void *bus, unsigned int bit);
void bus_read_config(void *bus, unsigned int offset, void *data, int size);
void bus_write_config(void *bus, unsigned int offset, const void *data, int size);
int bus_create_queues(void *bus, int count, const char *const names[], void *const args[], void *queues[]);
void bus_start(void *bus);
int bus_queue_add(void *queue, void *cookie, const struct virtio_segment *segments, int readable, int writable);
void *bus_queue_remove(void *queue, uint32_t *length);
int bus_queue_free(void *queue);
void bus_queue_notify(void *queue);
void bus_queue_disable(void *queue);
int bus_queue_enable(void *queue); // Whether it already has more

// Called by the FreeBSD side
int linux_virtio_attach(void *bus, void *device, void **linux_device);
void linux_virtio_interrupt(void *arg);
void linux_virtio_config_changed(void *device);
