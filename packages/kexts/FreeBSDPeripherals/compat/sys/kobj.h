// How drivers call each other's methods. FreeBSD generates the callers, <name>_if.h, from <name>_if.m.
#pragma once
#include <sys/bus.h>

typedef void (*kobjop_t)(void);

typedef struct kobj_method {
	struct kobjop_desc *desc;
	kobjop_t func;
} kobj_method_t;

typedef struct kobjop_desc {
	unsigned int id;
	kobj_method_t deflt;
} *kobjop_desc_t;

// The callers look methods up in ((kobj_t)dev)->ops, which gives the device itself here. So does ops->cls.
typedef struct {
	struct {
		char cls[1];
	} ops[1];
} *kobj_t;

#define KOBJOPLOOKUP(dev, op) _m = compat_method((device_t)(dev), ID_##op, op##_desc.deflt.func)
kobjop_t compat_method(device_t dev, int id, kobjop_t otherwise);
kobj_method_t *kobj_lookup_method(void *dev, kobj_method_t **cache, kobjop_desc_t desc);
void kobj_error_method(void);

// Numbers for the methods that the layer does not call itself. packages/kexts/freebsd.sh lists the generated ones.
enum {
	ID_bus_activate_resource = ID_other,
	ID_bus_add_child,
	ID_bus_adjust_resource,
	ID_bus_child_deleted,
	ID_bus_child_detached,
	ID_bus_child_pnpinfo,
	ID_bus_deactivate_resource,
	ID_bus_driver_added,
	ID_bus_get_device_path,
	ID_bus_probe_nomatch,
	ID_bus_write_ivar,
	ID_device_identify,
#include <method_ids.h>
};

#define BUS_READ_IVAR(bus, dev, index, value) \
	((int (*)(device_t, device_t, int, uintptr_t *))compat_method(bus, ID_bus_read_ivar, \
	    kobj_error_method))(bus, dev, index, value)
#define BUS_WRITE_IVAR(bus, dev, index, value) \
	((int (*)(device_t, device_t, int, uintptr_t))compat_method(bus, ID_bus_write_ivar, \
	    kobj_error_method))(bus, dev, index, value)

// The layer's version returns nothing.
#undef __BUS_ACCESSOR
#define __BUS_ACCESSOR(varp, var, ivarp, ivar, type) \
	static __inline type varp##_get_##var(device_t dev) \
	{ \
		uintptr_t value = 0; \
		BUS_READ_IVAR(device_get_parent(dev), dev, ivarp##_IVAR_##ivar, &value); \
		return ((type)value); \
	} \
	static __inline void varp##_set_##var(device_t dev, type value) \
	{ \
		BUS_WRITE_IVAR(device_get_parent(dev), dev, ivarp##_IVAR_##ivar, (uintptr_t)value); \
	}
