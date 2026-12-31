// The bus of PS/2 keyboards and mice, in the place of FreeBSD's version, which needs its ISA or ACPI bus.
#include <sys/param.h>
#include <sys/bus.h>
#include <sys/rman.h>
#include <machine/bus.h>
#include <machine/cpufunc.h>
#include <dev/atkbdc/atkbdcreg.h>
#include <isa/isareg.h>
#include <shared.h>
#include "storage.h"

static struct resource *
ps2_alloc_resource(device_t dev, device_t child, int type, int *rid, unsigned long start, unsigned long end,
    unsigned long count, u_int flags)
{
	struct resource *r = malloc(sizeof(*r), M_TEMP, M_WAITOK | M_ZERO);

	r->r_type = type;
	r->r_bustag = BUS_SPACE_TAG_IO;
	r->r_bushandle = type == SYS_RES_IRQ ? bus_get_resource_start(child, type, *rid) : start;
	return (r);
}

static int
ps2_release_resource(device_t dev, device_t child, int type, int rid, struct resource *r)
{
	free(r, M_TEMP);
	return (0);
}

static int
ps2_setup_intr(device_t dev, device_t child, struct resource *r, int flags, driver_filter_t *filter,
    driver_intr_t *handler, void *arg, void **cookie)
{
	*cookie = NULL;
	return (storage_ps2_interrupt(rman_get_start(r), handler, arg) == 0 ? 0 : ENXIO);
}

static device_t
ps2_add_child(device_t dev, u_int order, const char *name, int unit)
{
	device_t child = device_add_child(dev, NULL, unit);

	strlcpy(child->device_name, name, sizeof(child->device_name));
	child->unit = unit; // The layer numbers all devices together, and these look each other up.
	return (child);
}

static device_method_t ps2_methods[] = {
	DEVMETHOD(bus_add_child, ps2_add_child),
	DEVMETHOD(bus_alloc_resource, ps2_alloc_resource),
	DEVMETHOD(bus_release_resource, ps2_release_resource),
	DEVMETHOD(bus_setup_intr, ps2_setup_intr),
	DEVMETHOD_END
};
static driver_t ps2_driver = { ATKBDC_DRIVER_NAME, ps2_methods, 1 };

// Both find their devices with Giant held.
void
storage_ps2_attach(void)
{
	device_t dev = device_add_child(NULL, NULL, 0);
	atkbdc_softc_t *sc = atkbdc_get_softc(0);

	dev->root = dev;
	dev->unit = 0;
	strlcpy(dev->device_name, ps2_driver.name, sizeof(dev->device_name));
	device_set_driver(dev, &ps2_driver);
	sc->port0 = ps2_alloc_resource(dev, dev, SYS_RES_IOPORT, NULL, IO_KBD, 0, 1, 0);
	sc->port1 = ps2_alloc_resource(dev, dev, SYS_RES_IOPORT, NULL, IO_KBD + KBD_STATUS_PORT, 0, 1, 0);
	// Without a controller, all bits are set.
	for (int i = 0; inb(IO_KBD + KBD_STATUS_PORT) & KBDS_INPUT_BUFFER_FULL; i++) {
		if (i == 65535)
			return;
	}
	mtx_lock(&Giant);
	atkbdc_attach_unit(0, sc, sc->port0, sc->port1);
	bus_identify_children(dev);
	bus_attach_children(dev);
	mtx_unlock(&Giant);
}

void
storage_run_with_giant(void (*handler)(void *), void *arg)
{
	mtx_lock(&Giant);
	handler(arg);
	mtx_unlock(&Giant);
}
