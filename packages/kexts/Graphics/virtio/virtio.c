// The Linux side: its virtio interface on FreeBSD's bus.
#include <linux/pci.h>
#include <linux/slab.h>

#include <drm/drm_gem_shmem_helper.h>

#include "virtgpu_drv.h"

extern struct virtio_driver *const linux_virtio_driver;

int
virtqueue_add_sgs(struct virtqueue *vq, struct scatterlist *sgs[], unsigned int readable, unsigned int writable,
    void *data, gfp_t gfp)
{
	struct virtio_segment segments[256];
	int counts[2] = { 0, 0 };
	int error;

	for (unsigned int i = 0; i < readable + writable; i++) {
		for (struct scatterlist *sg = sgs[i]; sg != NULL; sg = sg_next(sg)) {
			vm_offset_t buffer = sg->dma_address;
			size_t size;

			for (size_t done = 0; done < sg->length; done += size) {
				int n = counts[0] + counts[1];

				if (n == ARRAY_SIZE(segments))
					return -EMSGSIZE;
				size = sg->length - done;
				if (buffer != 0)
					size = min(size, PAGE_SIZE - offset_in_page(buffer + done));
				segments[n].address = buffer != 0 ? vtophys(buffer + done) : sg_phys(sg);
				segments[n].length = size;
				counts[i >= readable]++;
			}
		}
	}
	error = bus_queue_add(vq->queue, data, segments, counts[0], counts[1]);
	vq->num_free = bus_queue_free(vq->queue);
	return -error;
}

void *
virtqueue_get_buf(struct virtqueue *vq, unsigned int *length)
{
	void *data = bus_queue_remove(vq->queue, length);

	vq->num_free = bus_queue_free(vq->queue);
	return data;
}

void
virtqueue_disable_cb(struct virtqueue *vq)
{
	bus_queue_disable(vq->queue);
}

bool
virtqueue_enable_cb(struct virtqueue *vq)
{
	return bus_queue_enable(vq->queue) == 0;
}

// FreeBSD checks whether the device wants to be told when it is about to be.
bool
virtqueue_kick_prepare(struct virtqueue *vq)
{
	return true;
}

int
virtio_find_vqs(struct virtio_device *vdev, unsigned int count, struct virtqueue *vqs[], struct virtqueue_info info[],
    struct irq_affinity *affinity)
{
	const char *names[ARRAY_SIZE(vdev->vqs)];
	void *args[ARRAY_SIZE(vdev->vqs)], *queues[ARRAY_SIZE(vdev->vqs)];
	int error;

	if (count > ARRAY_SIZE(vdev->vqs))
		return -EINVAL;
	for (unsigned int i = 0; i < count; i++) {
		vdev->vqs[i].vdev = vdev;
		vdev->vqs[i].callback = info[i].callback;
		names[i] = info[i].name;
		args[i] = &vdev->vqs[i];
	}
	error = bus_create_queues(vdev->bus, count, names, args, queues);
	if (error != 0)
		return -error;
	for (unsigned int i = 0; i < count; i++) {
		vdev->vqs[i].queue = queues[i];
		vdev->vqs[i].num_free = bus_queue_free(queues[i]);
		vqs[i] = &vdev->vqs[i];
	}
	return 0;
}

void
virtio_device_ready(struct virtio_device *vdev)
{
	bus_start(vdev->bus);
	// FreeBSD's queues start with interrupts off.
	for (unsigned int i = 0; i < ARRAY_SIZE(vdev->vqs); i++)
		bus_queue_enable(vdev->vqs[i].queue);
}

// FreeBSD's bus resets the device and frees its queues when the driver fails to attach.
void
virtio_reset_device(struct virtio_device *vdev)
{
}

static void
del_vqs(struct virtio_device *vdev)
{
}

static const struct virtio_config_ops config_ops = {
	.del_vqs = del_vqs,
};

void
linux_virtio_interrupt(void *arg)
{
	struct virtqueue *vq = arg;

	vq->callback(vq);
}

void
linux_virtio_config_changed(void *device)
{
	linux_virtio_driver->config_changed(device);
}

int
linux_virtio_attach(void *bus, void *device, void **linux_device)
{
	struct pci_dev *pci = drm_gem_shmem_pci_device(device);
	struct virtio_device *vdev = kzalloc(sizeof(*vdev), GFP_KERNEL);
	int error;

	if (IS_ERR(pci))
		return -PTR_ERR(pci);
	if (vdev == NULL)
		return ENOMEM;
	vdev->bus = bus;
	vdev->config = &config_ops;
	vdev->dev.parent = &pci->dev;
	error = linux_virtio_driver->probe(vdev);
	if (error != 0)
		return -error;
	*linux_device = vdev;
	drm_gem_shmem_register(vdev->priv);
	return 0;
}

// Linux's virtgpu_vram.c, which lets programs map memory of the host, is under the GPL.
bool
virtio_gpu_is_vram(struct virtio_gpu_object *bo)
{
	return false;
}

int
virtio_gpu_vram_create(struct virtio_gpu_device *vgdev, struct virtio_gpu_object_params *params,
    struct virtio_gpu_object **bo)
{
	return -EOPNOTSUPP;
}

struct sg_table *
virtio_gpu_vram_map_dma_buf(struct virtio_gpu_object *bo, struct device *dev, enum dma_data_direction direction)
{
	return ERR_PTR(-EOPNOTSUPP);
}

void
virtio_gpu_vram_unmap_dma_buf(struct device *dev, struct sg_table *sgt, enum dma_data_direction direction)
{
}
