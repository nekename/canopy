// Included before the driver's sources: what it needs of Linux beyond LinuxKPI.
#pragma once

#include <linux/device.h>
#include <linux/dma-fence.h>
#include <linux/dma-fence-array.h>
#include <linux/mm.h>
#include <linux/module.h>
#include <linux/pci.h>
#include <linux/scatterlist.h>
#include <linux/uaccess.h>
#include <linux/uuid.h>

typedef guid_t uuid_t;
#define uuid_copy guid_copy
#define import_uuid import_guid

#define MODULE_DEVICE_TABLE_BUS_virtio(bus, table)
#define trace_dma_fence_emit(fence)
#define __is_aligned(x, size) (((uintptr_t)(x) & ((size) - 1)) == 0)
#define devm_request_mem_region(dev, start, size, name) true
#define pci_is_vga(pdev) ((pdev)->class >> 8 == PCI_CLASS_DISPLAY_VGA)

// The driver's buffers may consist of pages that are not contiguous, which Linux's allocator rules out. So their
// address goes to virtqueue_add_sgs() in the field for DMA addresses, which virtio does not use.
static inline void
sg_init_buffer(struct scatterlist *sg, const void *buffer, unsigned int size)
{
	sg_init_one(sg, buffer, size);
	sg->dma_address = (dma_addr_t)buffer;
}
#define sg_init_one sg_init_buffer
#define is_vmalloc_addr(address) false

static inline long
strncpy_from_user(char *to, const char __user *from, long size)
{
	for (long i = 0; i < size; i++) {
		if (copy_from_user(&to[i], &from[i], 1) != 0)
			return -EFAULT;
		if (to[i] == '\0')
			return i;
	}
	return size;
}

// Whether all fences in this one belong to a context
static inline bool
dma_fence_match_context(struct dma_fence *fence, u64 context)
{
	struct dma_fence_array *array = to_dma_fence_array(fence);

	if (array == NULL)
		return fence->context == context;
	for (unsigned int i = 0; i < array->num_fences; i++) {
		if (array->fences[i]->context != context)
			return false;
	}
	return true;
}
