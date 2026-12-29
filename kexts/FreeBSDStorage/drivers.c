// The FreeBSD drivers in this extension, for the compatibility layer to try on each controller.
#include <sys/bus.h>

extern driver_t *DRIVER_MODULE_NAME(ahci, pci);
extern driver_t *DRIVER_MODULE_NAME(ahcich, ahci);
extern driver_t *DRIVER_MODULE_NAME(nvme, pci);
extern driver_t *DRIVER_MODULE_NAME(virtio_pci_legacy, pci);
extern driver_t *DRIVER_MODULE_NAME(virtio_pci_modern, pci);
extern driver_t *DRIVER_MODULE_NAME(virtio_blk, virtio_pci);

HAIKU_FBSD_DRIVERS_GLUE(FreeBSDStorage);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);

// The layer calls this for each device on a bus that a driver provides.
driver_t *
__haiku_select_miibus_driver(device_t dev)
{
	driver_t *virtio[] = {
		DRIVER_MODULE_NAME(virtio_blk, virtio_pci),
		NULL
	};

	if (strcmp(device_get_name(dev), "ahcich") == 0)
		return (DRIVER_MODULE_NAME(ahcich, ahci));
	if (strcmp(device_get_name(device_get_parent(dev)), "virtio_pci") == 0)
		return (__haiku_probe_drivers(dev, virtio));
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
	driver_t *drivers[] = {
		DRIVER_MODULE_NAME(ahci, pci),
		DRIVER_MODULE_NAME(nvme, pci),
		DRIVER_MODULE_NAME(virtio_pci_legacy, pci),
		DRIVER_MODULE_NAME(virtio_pci_modern, pci),
		NULL
	};

	_fbsd_init_hardware_pci(drivers);
}
