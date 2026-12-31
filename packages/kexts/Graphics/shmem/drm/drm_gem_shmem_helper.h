// Buffers in ordinary memory for drivers of cards without their own. Written from the calls that virtio-gpu makes, as
// Linux's version is under the GPL.
#pragma once

#include <drm/drm_file.h>
#include <drm/drm_gem.h>
#include <drm/drm_ioctl.h>
#include <drm/drm_mode.h>

// Pages and mappings are made when first needed, and stay until the buffer is freed.
struct drm_gem_shmem_object {
	struct drm_gem_object base;
	struct page **pages;
	struct sg_table *sgt;
	void *vaddr;
};
#define to_drm_gem_shmem_obj(object) container_of(object, struct drm_gem_shmem_object, base)

extern const struct drm_gem_object_funcs drm_gem_shmem_funcs;
extern const struct vm_operations_struct drm_gem_shmem_vm_ops;

struct drm_gem_shmem_object *drm_gem_shmem_create(struct drm_device *dev, size_t size);
void drm_gem_shmem_free(struct drm_gem_shmem_object *shmem);
struct sg_table *drm_gem_shmem_get_pages_sgt(struct drm_gem_shmem_object *shmem);

void drm_gem_shmem_object_print_info(struct drm_printer *p, unsigned int indent, const struct drm_gem_object *object);
int drm_gem_shmem_object_pin(struct drm_gem_object *object);
void drm_gem_shmem_object_unpin(struct drm_gem_object *object);
struct sg_table *drm_gem_shmem_object_get_sg_table(struct drm_gem_object *object);
int drm_gem_shmem_object_vmap(struct drm_gem_object *object, struct iosys_map *map);
void drm_gem_shmem_object_vunmap(struct drm_gem_object *object, struct iosys_map *map);
int drm_gem_shmem_dumb_create(struct drm_file *file, struct drm_device *dev, struct drm_mode_create_dumb *args);
int drm_gem_shmem_object_mmap(struct drm_gem_object *object, struct vm_area_struct *vma);

// Linux's device for a FreeBSD device that a driver of FreeBSD's kind has attached to
struct pci_dev *drm_gem_shmem_pci_device(device_t device);

// Lets programs map the buffers of a driver, and shows the kernel's console on its display. Its device must be
// registered.
void drm_gem_shmem_register(struct drm_device *dev);
