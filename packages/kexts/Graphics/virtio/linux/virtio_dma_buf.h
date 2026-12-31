#pragma once

#include <linux/dma-buf.h>
#include <linux/uuid.h>
#include <linux/virtio.h>

struct virtio_dma_buf_ops {
	struct dma_buf_ops ops;
	int (*device_attach)(struct dma_buf *buffer, struct dma_buf_attachment *attachment);
	int (*get_uuid)(struct dma_buf *buffer, uuid_t *uuid);
};

static inline int
virtio_dma_buf_attach(struct dma_buf *buffer, struct dma_buf_attachment *attachment)
{
	const struct virtio_dma_buf_ops *ops = container_of(buffer->ops, struct virtio_dma_buf_ops, ops);

	return ops->device_attach != NULL ? ops->device_attach(buffer, attachment) : 0;
}

#define virtio_dma_buf_export dma_buf_export

static inline bool
is_virtio_dma_buf(struct dma_buf *buffer)
{
	return buffer->ops->attach == virtio_dma_buf_attach;
}

static inline int
virtio_dma_buf_get_uuid(struct dma_buf *buffer, uuid_t *uuid)
{
	return container_of(buffer->ops, struct virtio_dma_buf_ops, ops)->get_uuid(buffer, uuid);
}
