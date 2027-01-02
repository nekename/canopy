// The I2C bus between FreeBSD's drivers for controllers and for the HID devices on them, in the place of FreeBSD's
// version, which needs all of its ACPI support.
#include <sys/param.h>
#include <sys/bus.h>
#include <sys/rman.h>
#include <shared.h>
#include "i2c.h"
#include <dev/iicbus/iicbus.h>
#include <dev/iicbus/iiconf.h>
#include "iicbus_if.h"

ACPI_HANDLE
acpi_get_handle(device_t dev)
{
	// Controllers have timings that their devices know.
	if (strcmp(device_get_name(device_get_parent(dev)), "iicbus") != 0)
		return (compat_i2c_devices());
	return (device_get_ivars(dev));
}

ACPI_STATUS
compat_acpi_descriptor(ACPI_HANDLE handle, ACPI_BUFFER *result)
{
	ACPI_OBJECT *object = malloc(sizeof(*object), M_TEMP, M_WAITOK | M_ZERO);

	object->Integer.Type = ACPI_TYPE_INTEGER;
	object->Integer.Value = handle->descriptor;
	result->Pointer = object;
	return (AE_OK);
}

ACPI_STATUS
AcpiEvaluateObject(ACPI_HANDLE handle, const char *method, void *arguments, ACPI_BUFFER *result)
{
	const uint16_t *timings = strcmp(method, "FMCN") == 0 ? handle->fast : handle->standard;
	ACPI_OBJECT *object;

	if (timings[0] == 0)
		return (AE_TYPE);
	object = malloc(4 * sizeof(*object), M_TEMP, M_WAITOK | M_ZERO);
	object->Package.Type = ACPI_TYPE_PACKAGE;
	object->Package.Count = 3;
	object->Package.Elements = object + 1;
	for (int i = 0; i < 3; i++) {
		object[i + 1].Integer.Type = ACPI_TYPE_INTEGER;
		object[i + 1].Integer.Value = timings[i];
	}
	result->Pointer = object;
	return (AE_OK);
}

ACPI_STATUS
AcpiGetObjectInfo(ACPI_HANDLE handle, ACPI_DEVICE_INFO **info)
{
	*info = malloc(sizeof(**info), M_TEMP, M_WAITOK | M_ZERO);
	(*info)->Valid = ACPI_VALID_HID | ACPI_VALID_UID;
	(*info)->HardwareId.String = handle->name;
	(*info)->UniqueId.String = handle->uid;
	return (AE_OK);
}

int
compat_acpi_id_probe(device_t dev, char **ids, char **match)
{
	for (int i = 0; ids[i] != NULL; i++) {
		if (strcmp(ids[i], compat_i2c_controller_name()) == 0) {
			if (match != NULL)
				*match = ids[i];
			return (BUS_PROBE_DEFAULT);
		}
	}
	return (ENXIO);
}

// Both buses here give their devices an interrupt. What it belongs to is in its handle.
static struct resource *
alloc_interrupt(void *service)
{
	struct resource *r = malloc(sizeof(*r), M_TEMP, M_WAITOK | M_ZERO);

	r->r_type = SYS_RES_IRQ;
	r->r_bushandle = (bus_space_handle_t)service;
	return (r);
}

static int
release_resource(device_t dev, device_t child, int type, int rid, struct resource *r)
{
	free(r, M_TEMP);
	return (0);
}

static int
setup_intr(device_t dev, device_t child, struct resource *r, int flags, driver_filter_t *filter,
    driver_intr_t *handler, void *arg, void **cookie)
{
	*cookie = compat_interrupt((void *)r->r_bushandle, filter != NULL ? (driver_intr_t *)filter : handler, arg);
	return (*cookie != NULL ? 0 : ENXIO);
}

static int
teardown_intr(device_t dev, device_t child, struct resource *r, void *cookie)
{
	compat_interrupt_stop(cookie);
	return (0);
}

static int
iicbus_probe(device_t dev)
{
	return (BUS_PROBE_GENERIC);
}

static int
iicbus_attach(device_t dev)
{
	struct iicbus_softc *sc = device_get_softc(dev);

	sc->dev = dev;
	mtx_init(&sc->lock, "iicbus", NULL, MTX_DEF);
	iicbus_reset(dev, IIC_FASTEST, 0, NULL);
	for (const struct i2c_device *device = compat_i2c_devices(); device != NULL; device = device->next)
		device_set_ivars(device_add_child(dev, NULL, -1), (void *)device);
	return (bus_attach_children(dev));
}

int
iicbus_read_ivar(device_t dev, device_t child, int which, uintptr_t *result)
{
	if (which != IICBUS_IVAR_ADDR)
		return (EINVAL);
	*result = ((ACPI_HANDLE)device_get_ivars(child))->address;
	return (0);
}

int
iicbus_child_location(device_t dev, device_t child, struct sbuf *sb)
{
	return (sbuf_printf(sb, "addr=%#x", ((ACPI_HANDLE)device_get_ivars(child))->address));
}

static struct resource *
iicbus_alloc_resource(device_t dev, device_t child, int type, int *rid, unsigned long start, unsigned long end,
    unsigned long count, u_int flags)
{
	return (type == SYS_RES_IRQ ? alloc_interrupt(((ACPI_HANDLE)device_get_ivars(child))->service) : NULL);
}

static device_method_t iicbus_methods[] = {
	DEVMETHOD(device_probe, iicbus_probe),
	DEVMETHOD(device_attach, iicbus_attach),
	DEVMETHOD(bus_read_ivar, iicbus_read_ivar),
	DEVMETHOD(bus_child_location, iicbus_child_location),
	DEVMETHOD(bus_alloc_resource, iicbus_alloc_resource),
	DEVMETHOD(bus_release_resource, release_resource),
	DEVMETHOD(bus_setup_intr, setup_intr),
	DEVMETHOD(bus_teardown_intr, teardown_intr),
	DEVMETHOD(iicbus_transfer, iicbus_transfer),
	DEVMETHOD_END
};
driver_t iicbus_driver = { "iicbus", iicbus_methods, sizeof(struct iicbus_softc) };

// The bus of controllers that are not on PCI
static struct resource *
acpi_alloc_resource(device_t dev, device_t child, int type, int *rid, unsigned long start, unsigned long end,
    unsigned long count, u_int flags)
{
	struct resource *r = alloc_interrupt(compat_i2c_controller);

	if (type == SYS_RES_MEMORY) {
		r->r_type = type;
		r->r_bustag = BUS_SPACE_TAG_MEM;
		r->r_bushandle = (bus_space_handle_t)compat_i2c_registers(&r->r_size);
		if (r->r_bushandle == 0) {
			free(r, M_TEMP);
			return (NULL);
		}
	}
	return (r);
}

static device_method_t acpi_methods[] = {
	DEVMETHOD(bus_alloc_resource, acpi_alloc_resource),
	DEVMETHOD(bus_release_resource, release_resource),
	DEVMETHOD(bus_setup_intr, setup_intr),
	DEVMETHOD(bus_teardown_intr, teardown_intr),
	DEVMETHOD_END
};
static driver_t acpi_driver = { "acpi", acpi_methods, 1 };

void
compat_i2c_attach(void)
{
	static int count;
	device_t dev = device_add_child(NULL, NULL, 0);

	dev->root = dev;
	dev->unit = count++;
	strlcpy(dev->device_name, acpi_driver.name, sizeof(dev->device_name));
	device_set_driver(dev, &acpi_driver);
	device_add_child(dev, NULL, -1);
	bus_attach_children(dev);
}
