// What only the sound drivers use.
#pragma once

#include <sys/rman.h>
#include <sys/unistd.h>
#include "nodes.h"

#ifndef M_TEMP
#define M_TEMP M_DEVBUF
#endif
#define MAXCOMLEN 19
#define __always_inline inline __attribute__((__always_inline__))
#define __assert_unreachable() __builtin_unreachable()
#define INTR_TYPE_AV 64
#define cv_broadcastpri(cv, priority) cv_broadcast(cv)
#define cv_timedwait_sig cv_timedwait
#define bus_generic_activate_resource kobj_error_method
#define bus_generic_deactivate_resource kobj_error_method
#define devfs_foreach_cdevpriv(dev, func, arg) 0
#define is_pci_device(dev) 1
#define bitcount32(value) __builtin_popcount(value)
#define dev_ref(dev)
// The layer keeps a bitmap of the numbers, which cannot have INT_MAX of them.
#define new_unrhdr(first, last, mutex) new_unrhdr(first, 1023, mutex)
#define D_TRACKCLOSE 0
#define strdup_flags(string, type, flags) strdup(string, type)
#define vasprintf(string, type, format, args) sound_vasprintf(string, format, args)
int sound_vasprintf(char **string, const char *format, va_list args);
#define strndup(string, length, type) sound_strndup(string, length)
char *sound_strndup(const char *string, size_t length);
#define bus_get_resource(dev, type, rid, start, count) \
	(*(start) = pci_read_config(dev, rid, 4) & ~3, *(count) = 0, 0)
#undef DEV_MODULE
#define DEV_MODULE(name, handler, arg) \
	static moduledata_t name##_module = { #name, handler, arg }; \
	DECLARE_MODULE(name, name##_module, SI_SUB_DRIVERS, SI_ORDER_MIDDLE)

// Mixers, channels and so on are objects with methods, but not devices. sound.c creates them.
struct kobj {
	driver_t *class;
};
#define KOBJ_FIELDS struct kobj kobj_header
#define KOBJ_CLASS_FIELDS const char *name; kobj_method_t *methods; size_t size
typedef struct kobj_class {
	KOBJ_CLASS_FIELDS;
} *kobj_class_t;
#define KOBJMETHOD(name, func) { &name##_desc, (kobjop_t)(1 ? func : (name##_t *)NULL) }
#define KOBJMETHOD_END { NULL, NULL }
#define DEFINE_CLASS(name, methods, size) struct kobj_class name##_class = { #name, methods, size }
#define OBJECTOPLOOKUP(object, op) _m = object_method((object), &op##_desc)
kobjop_t object_method(void *object, kobjop_desc_t desc);
kobj_t kobj_create(kobj_class_t class, struct malloc_type *type, int flags);
static inline void
kobj_init(kobj_t object, kobj_class_t class)
{
	((struct kobj *)object)->class = class;
}
void kobj_delete(kobj_t object, struct malloc_type *type);

// The functions for files call the device this, except for mmap, which nothing calls.
static struct cdev *const i_dev = NULL;
#undef devfs_set_cdevpriv
#undef devfs_get_cdevpriv
#define devfs_set_cdevpriv(data, destructor) (i_dev->si_private = (data), i_dev->si_destructor = (destructor), 0)
#define devfs_get_cdevpriv(data) (*(data) = i_dev->si_private, 0)

#undef make_dev
#define make_dev sound_make_dev
struct cdev *sound_make_dev(struct cdevsw *devsw, int unit, int uid, int gid, int mode, const char *format, ...);

// Sound devices are numbered from 0, as their number is in the name of their nodes. Other devices keep the layer's.
int sound_unit(device_t dev);
const char *sound_nameunit(device_t dev);
void *sound_softc(int unit);
#define SOUND_DEVICES 32
#define device_get_unit(dev) sound_unit(dev)
#define device_get_nameunit(dev) sound_nameunit(dev)
#undef devclass_get_softc
#undef devclass_get_maxunit
#define devclass_create(name) ((devclass_t)1)
#define devclass_get_softc(class, unit) sound_softc(unit)
#define devclass_get_maxunit(class) SOUND_DEVICES
