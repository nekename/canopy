// Buffers in ordinary memory: see drm_gem_shmem_helper.h.
#include <linux/fs.h>
#include <linux/iosys-map.h>
#include <linux/pci.h>
#include <linux/shmem_fs.h>
#include <linux/slab.h>
#include <linux/vmalloc.h>
#include <linux/workqueue.h>

#include <drm/drm_client.h>
#include <drm/drm_device.h>
#include <drm/drm_drv.h>
#include <drm/drm_fourcc.h>
#include <drm/drm_framebuffer.h>
#include <drm/drm_gem_shmem_helper.h>
#include <drm/drm_prime.h>
#include <drm/drm_simple_kms_helper.h>
#include <drm/drm_vma_manager.h>

#include "pd_dri_cdev.h"

void pd_drm_mmap_add(const char *name, int (*map)(struct linux_file *file, off_t offset, size_t size, int prot,
    uint64_t *pages, unsigned int *wimg, void (**release)(void *), void **release_arg));
void pd_amdgpu_fb_register(struct drm_device *dev);

static DEFINE_MUTEX(shmem_lock);

const struct vm_operations_struct drm_gem_shmem_vm_ops;

struct drm_gem_shmem_object *
drm_gem_shmem_create(struct drm_device *dev, size_t size)
{
	struct drm_gem_shmem_object *shmem;
	int error;

	size = PAGE_ALIGN(size);
	if (dev->driver->gem_create_object != NULL) {
		struct drm_gem_object *object = dev->driver->gem_create_object(dev, size);

		if (IS_ERR(object))
			return ERR_CAST(object);
		shmem = to_drm_gem_shmem_obj(object);
	} else if ((shmem = kzalloc(sizeof(*shmem), GFP_KERNEL)) == NULL) {
		return ERR_PTR(-ENOMEM);
	}
	if (shmem->base.funcs == NULL)
		shmem->base.funcs = &drm_gem_shmem_funcs;
	error = drm_gem_object_init(dev, &shmem->base, size);
	if (error == 0)
		error = drm_gem_create_mmap_offset(&shmem->base);
	if (error != 0) {
		drm_gem_object_release(&shmem->base);
		kfree(shmem);
		return ERR_PTR(error);
	}
	return shmem;
}

static void
put_pages(struct page **pages, size_t count)
{
	for (size_t i = 0; i < count; i++)
		put_page(pages[i]);
	kvfree(pages);
}

void
drm_gem_shmem_free(struct drm_gem_shmem_object *shmem)
{
	if (shmem->vaddr != NULL)
		vunmap(shmem->vaddr);
	if (shmem->sgt != NULL) {
		sg_free_table(shmem->sgt);
		kfree(shmem->sgt);
	}
	if (shmem->pages != NULL)
		put_pages(shmem->pages, shmem->base.size >> PAGE_SHIFT);
	drm_gem_object_release(&shmem->base);
	kfree(shmem);
}

static int
get_pages(struct drm_gem_shmem_object *shmem)
{
	size_t count = shmem->base.size >> PAGE_SHIFT;
	struct page **pages;
	int error = 0;

	mutex_lock(&shmem_lock);
	if (shmem->pages == NULL) {
		pages = kvmalloc_array(count, sizeof(*pages), GFP_KERNEL);
		if (pages == NULL)
			error = -ENOMEM;
		for (size_t i = 0; error == 0 && i < count; i++) {
			pages[i] = shmem_read_mapping_page(shmem->base.filp->f_shmem, i);
			if (IS_ERR(pages[i])) {
				error = PTR_ERR(pages[i]);
				put_pages(pages, i);
			}
		}
		if (error == 0)
			shmem->pages = pages;
	}
	mutex_unlock(&shmem_lock);
	return error;
}

struct sg_table *
drm_gem_shmem_object_get_sg_table(struct drm_gem_object *object)
{
	struct drm_gem_shmem_object *shmem = to_drm_gem_shmem_obj(object);
	int error = get_pages(shmem);

	return error != 0 ? ERR_PTR(error) :
	    drm_prime_pages_to_sg(object->dev, shmem->pages, object->size >> PAGE_SHIFT);
}

struct sg_table *
drm_gem_shmem_get_pages_sgt(struct drm_gem_shmem_object *shmem)
{
	if (shmem->sgt == NULL) {
		struct sg_table *sgt = drm_gem_shmem_object_get_sg_table(&shmem->base);

		if (IS_ERR(sgt))
			return sgt;
		shmem->sgt = sgt;
	}
	return shmem->sgt;
}

int
drm_gem_shmem_object_vmap(struct drm_gem_object *object, struct iosys_map *map)
{
	struct drm_gem_shmem_object *shmem = to_drm_gem_shmem_obj(object);
	int error = get_pages(shmem);

	if (error != 0)
		return error;
	mutex_lock(&shmem_lock);
	if (shmem->vaddr == NULL)
		shmem->vaddr = vmap(shmem->pages, object->size >> PAGE_SHIFT, VM_MAP, PAGE_KERNEL);
	mutex_unlock(&shmem_lock);
	if (shmem->vaddr == NULL)
		return -ENOMEM;
	iosys_map_set_vaddr(map, shmem->vaddr);
	return 0;
}

void
drm_gem_shmem_object_vunmap(struct drm_gem_object *object, struct iosys_map *map)
{
}

int
drm_gem_shmem_object_pin(struct drm_gem_object *object)
{
	return get_pages(to_drm_gem_shmem_obj(object));
}

void
drm_gem_shmem_object_unpin(struct drm_gem_object *object)
{
}

void
drm_gem_shmem_object_print_info(struct drm_printer *p, unsigned int indent, const struct drm_gem_object *object)
{
}

// Programs map buffers through map_pages.
int
drm_gem_shmem_object_mmap(struct drm_gem_object *object, struct vm_area_struct *vma)
{
	return -EINVAL;
}

int
drm_gem_shmem_dumb_create(struct drm_file *file, struct drm_device *dev, struct drm_mode_create_dumb *args)
{
	struct drm_gem_shmem_object *shmem;
	int error;

	args->pitch = ALIGN(DIV_ROUND_UP(args->width * args->bpp, 8), 64);
	args->size = PAGE_ALIGN((u64)args->pitch * args->height);
	shmem = drm_gem_shmem_create(dev, args->size);
	if (IS_ERR(shmem))
		return PTR_ERR(shmem);
	error = drm_gem_handle_create(file, &shmem->base, &args->handle);
	drm_gem_object_put(&shmem->base);
	return error;
}

static void
free_object(struct drm_gem_object *object)
{
	drm_gem_shmem_free(to_drm_gem_shmem_obj(object));
}

const struct drm_gem_object_funcs drm_gem_shmem_funcs = {
	.free = free_object,
	.print_info = drm_gem_shmem_object_print_info,
	.pin = drm_gem_shmem_object_pin,
	.unpin = drm_gem_shmem_object_unpin,
	.get_sg_table = drm_gem_shmem_object_get_sg_table,
	.vmap = drm_gem_shmem_object_vmap,
	.vunmap = drm_gem_shmem_object_vunmap,
	.mmap = drm_gem_shmem_object_mmap,
	.vm_ops = &drm_gem_shmem_vm_ops,
};

// The reference to a buffer that a mapping holds. XNU drops it where the buffer cannot be freed.
struct mapping {
	struct work_struct work;
	struct drm_gem_object *object;
};

static void
unmap_work(struct work_struct *work)
{
	struct mapping *mapping = container_of(work, struct mapping, work);

	drm_gem_object_put(mapping->object);
	kfree(mapping);
}

static void
unmap(void *arg)
{
	schedule_work(&((struct mapping *)arg)->work);
}

static int
map_pages(struct linux_file *file, off_t offset, size_t size, int prot, uint64_t *pages, unsigned int *wimg,
    void (**release)(void *), void **release_arg)
{
	struct drm_file *client = file->private_data;
	struct drm_vma_offset_manager *manager = client->minor->dev->vma_offset_manager;
	struct drm_gem_object *object = NULL;
	struct drm_vma_offset_node *node;
	struct mapping *mapping;
	int error;

	drm_vma_offset_lock_lookup(manager);
	node = drm_vma_offset_exact_lookup_locked(manager, offset >> PAGE_SHIFT, size >> PAGE_SHIFT);
	if (node != NULL) {
		object = container_of(node, struct drm_gem_object, vma_node);
		if (!kref_get_unless_zero(&object->refcount))
			object = NULL;
	}
	drm_vma_offset_unlock_lookup(manager);
	if (object == NULL)
		return -EINVAL;

	mapping = kzalloc(sizeof(*mapping), GFP_KERNEL);
	if (!drm_vma_node_is_allowed(node, client))
		error = -EACCES;
	else if (object->import_attach != NULL)
		error = -EINVAL;
	else if (mapping == NULL)
		error = -ENOMEM;
	else
		error = get_pages(to_drm_gem_shmem_obj(object));
	if (error != 0) {
		kfree(mapping);
		drm_gem_object_put(object);
		return error;
	}
	for (size_t i = 0; i < size >> PAGE_SHIFT; i++)
		pages[i] = page_to_phys(to_drm_gem_shmem_obj(object)->pages[i]) >> PAGE_SHIFT;
	mapping->object = object;
	INIT_WORK(&mapping->work, unmap_work);
	*wimg = PD_DRI_WIMG_DEFAULT;
	*release = unmap;
	*release_arg = mapping;
	return 0;
}

// The kernel's console draws in memory without saying so, and the card has to be told what to show, so its buffer is
// shown again every 50 ms. This does nothing while a program shows its own.
static struct drm_client_buffer *console;

static void
show_console(struct work_struct *work)
{
	drm_client_framebuffer_flush(console, NULL);
	schedule_delayed_work(to_delayed_work(work), msecs_to_jiffies(50));
}
static DECLARE_DELAYED_WORK(console_work, show_console);

// PureDarwin's display client asks for buffers through these.
void
pd_drm_fb_free_pinned(struct drm_client_buffer *buffer)
{
	if (buffer == console) {
		cancel_delayed_work_sync(&console_work);
		console = NULL;
	}
	drm_client_framebuffer_delete(buffer);
}

struct drm_client_buffer *
pd_drm_fb_alloc_pinned(struct drm_client_dev *client, u32 width, u32 height, u64 *address)
{
	struct drm_client_buffer *buffer = drm_client_framebuffer_create(client, width, height, DRM_FORMAT_XRGB8888);
	struct iosys_map map;
	int error;

	if (IS_ERR(buffer))
		return buffer;
	error = drm_client_buffer_vmap(buffer, &map);
	if (error != 0) {
		drm_client_framebuffer_delete(buffer);
		return ERR_PTR(error);
	}
	*address = (u64)map.vaddr; // The pages are not contiguous.
	if (console != NULL)
		cancel_delayed_work_sync(&console_work);
	console = buffer;
	schedule_delayed_work(&console_work, msecs_to_jiffies(50));
	return buffer;
}

struct pci_dev *
drm_gem_shmem_pci_device(device_t device)
{
	struct pci_dev *pci = kzalloc(sizeof(*pci), GFP_KERNEL);
	int error;

	if (pci == NULL)
		return ERR_PTR(-ENOMEM);
	// The layer describes the device here only once a driver of Linux's kind has loaded. LinuxKPI fails without it.
	if (device_get_ivars(device) == NULL)
		device_set_ivars(device, kzalloc(sizeof(struct pci_devinfo), GFP_KERNEL));
	error = linux_pci_attach_device(device, NULL, NULL, pci);
	if (error != 0)
		return ERR_PTR(-error);
	dma_set_mask_and_coherent(&pci->dev, DMA_BIT_MASK(64));
	return pci;
}

void
drm_gem_shmem_register(struct drm_device *dev)
{
	pd_drm_mmap_add(dev->driver->name, map_pages);
	if (dev->mode_config.num_crtc != 0)
		pd_amdgpu_fb_register(dev);
}

static const struct drm_encoder_funcs encoder_funcs = {
	.destroy = drm_encoder_cleanup,
};

int
drm_simple_encoder_init(struct drm_device *dev, struct drm_encoder *encoder, int type)
{
	return drm_encoder_init(dev, encoder, &encoder_funcs, type, NULL);
}
