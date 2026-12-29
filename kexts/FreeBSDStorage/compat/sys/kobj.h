// How drivers call each other's methods. FreeBSD generates the callers, <name>_if.h, from <name>_if.m.
#pragma once
#include <sys/bus.h>

typedef void (*kobjop_t)(void);

struct kobjop_desc {
	unsigned int id;
	struct {
		struct kobjop_desc *desc;
		kobjop_t func;
	} deflt;
};

// The callers look methods up in ((kobj_t)dev)->ops, which gives the device itself here.
typedef struct {
	char ops[1];
} *kobj_t;

#define KOBJOPLOOKUP(dev, op) _m = storage_method((device_t)(dev), ID_##op, op##_desc.deflt.func)
kobjop_t storage_method(device_t dev, int id, kobjop_t otherwise);
void kobj_error_method(void);

// Numbers for the methods that the layer does not call itself.
enum {
	ID_bus_child_detached = ID_other,
	ID_bus_child_pnpinfo,
	ID_bus_driver_added,
	ID_bus_write_ivar,
	ID_virtio_attach_completed,
	ID_virtio_config_change,
	ID_virtio_bus_alloc_virtqueues,
	ID_virtio_bus_config_generation,
	ID_virtio_bus_finalize_features,
	ID_virtio_bus_negotiate_features,
	ID_virtio_bus_notify_vq,
	ID_virtio_bus_poll,
	ID_virtio_bus_read_device_config,
	ID_virtio_bus_reinit,
	ID_virtio_bus_reinit_complete,
	ID_virtio_bus_setup_intr,
	ID_virtio_bus_stop,
	ID_virtio_bus_with_feature,
	ID_virtio_bus_write_device_config,
	ID_virtio_pci_disable_vq,
	ID_virtio_pci_get_vq_notify_off,
	ID_virtio_pci_get_vq_size,
	ID_virtio_pci_read_isr,
	ID_virtio_pci_register_cfg_msix,
	ID_virtio_pci_register_vq_msix,
	ID_virtio_pci_set_vq,
};

#define BUS_READ_IVAR(bus, dev, index, value) \
	((int (*)(device_t, device_t, int, uintptr_t *))storage_method(bus, ID_bus_read_ivar, \
	    kobj_error_method))(bus, dev, index, value)
#define BUS_WRITE_IVAR(bus, dev, index, value) \
	((int (*)(device_t, device_t, int, uintptr_t))storage_method(bus, ID_bus_write_ivar, \
	    kobj_error_method))(bus, dev, index, value)
