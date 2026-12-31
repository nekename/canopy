// The FreeBSD side: gives the driver the graphics card that the firmware's framebuffer is on.
#include <sys/param.h>
#include <sys/bus.h>
#include <dev/pci/pcivar.h>

#include "screen.h"

int pd_drm_vsnprintf(char *, size_t, const char *, va_list);
extern int (*pd_driver_vsnprintf)(char *, size_t, const char *, va_list);

void *pd_pci_iokit_device(uint8_t bus, uint8_t slot, uint8_t function);

static int
screen_probe(device_t dev)
{
	struct screen screen;
	void *pci = pd_pci_iokit_device(pci_get_bus(dev), pci_get_slot(dev), pci_get_function(dev));

	return (firmware_screen(pci, &screen) == 0 ? BUS_PROBE_GENERIC : ENXIO);
}

static int
screen_attach(device_t dev)
{
	struct screen screen;
	void *pci = pd_pci_iokit_device(pci_get_bus(dev), pci_get_slot(dev), pci_get_function(dev));

	if (firmware_screen(pci, &screen) != 0)
		return (ENXIO);
	return (linux_screen_attach(dev, &screen));
}

static device_method_t screen_methods[] = {
	DEVMETHOD(device_probe, screen_probe),
	DEVMETHOD(device_attach, screen_attach),
	DEVMETHOD_END
};
static driver_t screen_driver = { "firmware_screen", screen_methods, sizeof(int) };

HAIKU_FBSD_DRIVERS_GLUE(FirmwareDisplay);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);
NO_HAIKU_FBSD_MII_DRIVER();
NO_HAIKU_REENABLE_INTERRUPTS();

int
HAIKU_CHECK_DISABLE_INTERRUPTS(device_t dev)
{
	return (1);
}

void
__haiku_init_hardware(void)
{
	driver_t *drivers[] = { &screen_driver, NULL };

	pd_driver_vsnprintf = pd_drm_vsnprintf;
	_fbsd_init_hardware_pci(drivers);
}

// The layer expects these of network drivers.
void pdos_net_input(void *ifp, const void *frame, size_t size) { }
void pdos_net_input_chain(void *ifp, void *mbuf) { }
void pdos_net_link(void *ifp, int up, uint64_t rate) { }
