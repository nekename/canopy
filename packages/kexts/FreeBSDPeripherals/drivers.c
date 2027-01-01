// The FreeBSD drivers in this extension.
#include <sys/bus.h>
#include "iokit.h"

#define DRIVERS(DRIVER) \
	DRIVER(aac, pci) \
	DRIVER(aacch, pci) \
	DRIVER(aacd, aac) \
	DRIVER(aacp, aac) \
	DRIVER(aacraid, pci) \
	DRIVER(aacraidp, aacraid) \
	DRIVER(ahci, pci) \
	DRIVER(ahcich, ahci) \
	DRIVER(atkbd, atkbdc) \
	DRIVER(bcm5974, hidbus) \
	DRIVER(ciss, pci) \
	DRIVER(ehci, pci) \
	DRIVER(hconf, hidbus) \
	DRIVER(hcons, hidbus) \
	DRIVER(hgame, hidbus) \
	DRIVER(hidbus, usbhid) \
	DRIVER(hidraw, hidbus) \
	DRIVER(hkbd, hidbus) \
	DRIVER(hms, hidbus) \
	DRIVER(hmt, hidbus) \
	DRIVER(hpen, hidbus) \
	DRIVER(hsctrl, hidbus) \
	DRIVER(mfi, pci) \
	DRIVER(mfid, mfi) \
	DRIVER(mfip, mfi) \
	DRIVER(mfisyspd, mfi) \
	DRIVER(mmc, sdhci_pci) \
	DRIVER(mmcsd, mmc) \
	DRIVER(mpi3mr, pci) \
	DRIVER(mpr, pci) \
	DRIVER(mps, pci) \
	DRIVER(mpt, pci) \
	DRIVER(mrsas, pci) \
	DRIVER(mvs, pci) \
	DRIVER(mvsch, mvs) \
	DRIVER(nvme, pci) \
	DRIVER(ohci, pci) \
	DRIVER(ps4dsacc, hidbus) \
	DRIVER(ps4dshead, hidbus) \
	DRIVER(ps4dshock, hidbus) \
	DRIVER(ps4dsmtp, hidbus) \
	DRIVER(ps5dsense, hidbus) \
	DRIVER(psm, atkbdc) \
	DRIVER(pvscsi, pci) \
	DRIVER(sdhci_pci, pci) \
	DRIVER(siis, pci) \
	DRIVER(siisch, siis) \
	DRIVER(smartpqi, pci) \
	DRIVER(snd_als4000, pci) \
	DRIVER(snd_atiixp, pci) \
	DRIVER(snd_cmi, pci) \
	DRIVER(snd_cs4281, pci) \
	DRIVER(snd_csa, pci) \
	DRIVER(snd_csapcm, csa) \
	DRIVER(snd_emu10k1, pci) \
	DRIVER(snd_emu10kx, pci) \
	DRIVER(snd_emu10kx_pcm, emu10kx) \
	DRIVER(snd_envy24, pci) \
	DRIVER(snd_envy24ht, pci) \
	DRIVER(snd_es137x, pci) \
	DRIVER(snd_fm801, pci) \
	DRIVER(snd_hda, hdac) \
	DRIVER(snd_hda, hdacc) \
	DRIVER(snd_hda, pci) \
	DRIVER(snd_hda_pcm, hdaa) \
	DRIVER(snd_hdsp, pci) \
	DRIVER(snd_hdsp_pcm, hdsp) \
	DRIVER(snd_hdspe, pci) \
	DRIVER(snd_hdspe_pcm, hdspe) \
	DRIVER(snd_ich, pci) \
	DRIVER(snd_maestro3, pci) \
	DRIVER(snd_neomagic, pci) \
	DRIVER(snd_solo, pci) \
	DRIVER(snd_t4dwave, pci) \
	DRIVER(snd_uaudio, uhub) \
	DRIVER(snd_via8233, pci) \
	DRIVER(snd_via82c686, pci) \
	DRIVER(snd_vibes, pci) \
	DRIVER(sym, pci) \
	DRIVER(u2f, hidbus) \
	DRIVER(ua_pcm, uaudio) \
	DRIVER(uhci, pci) \
	DRIVER(uhub, uhub) \
	DRIVER(uhub, usbus) \
	DRIVER(umass, uhub) \
	DRIVER(usbhid, uhub) \
	DRIVER(usbus, ehci) \
	DRIVER(usbus, ohci) \
	DRIVER(usbus, uhci) \
	DRIVER(usbus, xhci) \
	DRIVER(virtio_blk, virtio_pci) \
	DRIVER(virtio_pci_legacy, pci) \
	DRIVER(virtio_pci_modern, pci) \
	DRIVER(virtio_scsi, virtio_pci) \
	DRIVER(xb360gp, hidbus) \
	DRIVER(xhci, pci)

#define DECLARE(name, bus) extern driver_t *DRIVER_MODULE_NAME(name, bus);
DRIVERS(DECLARE)

#define ENTRY(name, bus) { #bus, &DRIVER_MODULE_NAME(name, bus) },
static const struct {
	const char *bus;
	driver_t **driver;
} all[] = {
	DRIVERS(ENTRY)
};

device_method_signature_t resolve_device_method(driver_t *driver, int id);

HAIKU_FBSD_DRIVERS_GLUE(FreeBSDPeripherals);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);

// Lists the drivers for devices on a bus, or for one device on it if that is named.
static void
find_drivers(const char *bus, const char *name, driver_t *drivers[nitems(all) + 1])
{
	int count = 0;

	for (int i = 0; i < nitems(all); i++) {
		if (strcmp(all[i].bus, bus) == 0 &&
		    (name[0] == '\0' || strcmp((*all[i].driver)->name, name) == 0))
			drivers[count++] = *all[i].driver;
	}
	drivers[count] = NULL;
}

// The layer calls this for each device on a bus that a driver provides.
driver_t *
__haiku_select_miibus_driver(device_t dev)
{
	driver_t *drivers[nitems(all) + 1];

	find_drivers(device_get_name(device_get_parent(dev)), device_get_name(dev), drivers);
	return (__haiku_probe_drivers(dev, drivers));
}

// Lets drivers change a bus before its devices attach.
void
compat_identify_children(device_t dev)
{
	driver_t *drivers[nitems(all) + 1];

	find_drivers(device_get_name(dev), "", drivers);
	for (int i = 0; drivers[i] != NULL; i++) {
		device_identify_t *identify = (device_identify_t *)resolve_device_method(drivers[i],
		    ID_device_identify);

		if (identify != NULL)
			identify(drivers[i], dev);
	}
}

driver_t *
compat_driver(const char *name)
{
	for (int i = 0; name != NULL && i < nitems(all); i++) {
		if (strcmp((*all[i].driver)->name, name) == 0)
			return (*all[i].driver);
	}
	return (NULL);
}

// Message-signalled interrupts need no masking until the driver's handler runs.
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

	if (compat_ps2 != NULL) {
		compat_ps2_attach();
		return;
	}
	find_drivers("pci", "", drivers);
	_fbsd_init_hardware_pci(drivers);
}
