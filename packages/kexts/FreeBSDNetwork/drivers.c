// The FreeBSD drivers in this extension.
#include <sys/bus.h>

#define DRIVERS(DRIVER) \
	DRIVER(ae, pci) \
	DRIVER(age, pci) \
	DRIVER(alc, pci) \
	DRIVER(ale, pci) \
	DRIVER(atlantic, pci) \
	DRIVER(bce, pci) \
	DRIVER(bfe, pci) \
	DRIVER(bge, pci) \
	DRIVER(dc, pci) \
	DRIVER(em, pci) \
	DRIVER(et, pci) \
	DRIVER(fxp, pci) \
	DRIVER(igb, pci) \
	DRIVER(igbv, pci) \
	DRIVER(igc, pci) \
	DRIVER(ix, pci) \
	DRIVER(ixl, pci) \
	DRIVER(jme, pci) \
	DRIVER(le, pci) \
	DRIVER(mskc, pci) \
	DRIVER(nfe, pci) \
	DRIVER(nge, pci) \
	DRIVER(re, pci) \
	DRIVER(rge, pci) \
	DRIVER(rl, pci) \
	DRIVER(sge, pci) \
	DRIVER(sis, pci) \
	DRIVER(skc, pci) \
	DRIVER(ste, pci) \
	DRIVER(stge, pci) \
	DRIVER(vge, pci) \
	DRIVER(vmx, pci) \
	DRIVER(vr, pci) \
	DRIVER(xl, pci) \
	DRIVER(msk, mskc) \
	DRIVER(sk, skc) \
	DRIVER(virtio_pci_legacy, pci) \
	DRIVER(virtio_pci_modern, pci) \
	DRIVER(vtnet, virtio_pci) \
	DRIVER(acphy, miibus) \
	DRIVER(amphy, miibus) \
	DRIVER(atphy, miibus) \
	DRIVER(axphy, miibus) \
	DRIVER(bmtphy, miibus) \
	DRIVER(brgphy, miibus) \
	DRIVER(ciphy, miibus) \
	DRIVER(dcphy, miibus) \
	DRIVER(e1000phy, miibus) \
	DRIVER(gentbi, miibus) \
	DRIVER(icsphy, miibus) \
	DRIVER(inphy, miibus) \
	DRIVER(ip1000phy, miibus) \
	DRIVER(jmphy, miibus) \
	DRIVER(lxtphy, miibus) \
	DRIVER(nsgphy, miibus) \
	DRIVER(nsphy, miibus) \
	DRIVER(nsphyter, miibus) \
	DRIVER(pnaphy, miibus) \
	DRIVER(pnphy, miibus) \
	DRIVER(qsphy, miibus) \
	DRIVER(rdcphy, miibus) \
	DRIVER(rgephy, miibus) \
	DRIVER(rlphy, miibus) \
	DRIVER(rlswitch, miibus) \
	DRIVER(smcphy, miibus) \
	DRIVER(tdkphy, miibus) \
	DRIVER(truephy, miibus) \
	DRIVER(ukphy, miibus) \
	DRIVER(xlphy, miibus) \
	DRIVER(xmphy, miibus)

#define DECLARE(name, bus) extern driver_t *DRIVER_MODULE_NAME(name, bus);
DRIVERS(DECLARE)

#define ENTRY(name, bus) { #bus, &DRIVER_MODULE_NAME(name, bus) },
static const struct {
	const char *bus;
	driver_t **driver;
} all[] = {
	DRIVERS(ENTRY)
};

HAIKU_FBSD_DRIVERS_GLUE(FreeBSDNetwork);
HAIKU_DRIVER_REQUIREMENTS(FBSD_FAST_TASKQUEUE);

static void
find_drivers(const char *bus, driver_t *drivers[nitems(all) + 1])
{
	int count = 0;

	for (int i = 0; i < nitems(all); i++) {
		if (strcmp(all[i].bus, bus) == 0)
			drivers[count++] = *all[i].driver;
	}
	drivers[count] = NULL;
}

// The layer calls this for each device on a driver's own bus: transceivers, and the ports of a card.
driver_t *
__haiku_select_miibus_driver(device_t dev)
{
	driver_t *drivers[nitems(all) + 1];

	find_drivers(device_get_name(device_get_parent(dev)), drivers);
	return (__haiku_probe_drivers(dev, drivers));
}

// Interrupt lines stay masked until the driver's handler has run.
int
HAIKU_CHECK_DISABLE_INTERRUPTS(device_t dev)
{
	return (1);
}

void
HAIKU_REENABLE_INTERRUPTS(device_t dev)
{
}

void
__haiku_init_hardware(void)
{
	driver_t *drivers[nitems(all) + 1];

	find_drivers("pci", drivers);
	_fbsd_init_hardware_pci(drivers);
}
