// Programs cannot map the buffers of sound devices, so this only makes the code for it compile.
#pragma once

struct ucred;
typedef struct vm_object {
	void *handle;
	vm_memattr_t memattr;
} *vm_object_t;

struct vm_page {
	int flags, valid;
};

struct cdev_pager_ops {
	int (*cdev_pg_ctor)(void *, vm_ooffset_t, vm_prot_t, vm_ooffset_t, struct ucred *, u_short *);
	void (*cdev_pg_dtor)(void *);
	int (*cdev_pg_fault)(vm_object_t, vm_ooffset_t, int, vm_page_t *);
	void (*cdev_pg_path)(void *, char *, size_t);
};

#define VM_PAGER_ERROR 1
#define VM_PAGER_OK 0
#define PG_FICTITIOUS 0
#define VM_PAGE_BITS_ALL 0
#define VM_OBJECT_WLOCK(object)
#define VM_OBJECT_WUNLOCK(object)
#define vm_page_updatefake(page, address, attribute)
#define vm_page_getfake(address, attribute) ((void)(address), (vm_page_t)NULL)
#define vm_page_replace(new, object, index, old)
#define dev_rel(dev)
#define dev_copyname(dev, path, length)
#define cdev_pager_allocate(handle, ...) ((void)(handle), (vm_object_t)NULL)
#define vm_object_deallocate(object)
#define SV_CURPROC_ABI() 0
#define SV_ABI_LINUX 1
#define PROT_READ 1
#define PROT_WRITE 2
#define PROT_EXEC 4
