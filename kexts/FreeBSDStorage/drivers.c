// The FreeBSD drivers in this extension, for the compatibility layer to try on each controller.
#include <sys/bus.h>

extern driver_t *DRIVER_MODULE_NAME(nvme, pci);

HAIKU_FBSD_DRIVERS_GLUE(FreeBSDStorage);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES);
NO_HAIKU_FBSD_MII_DRIVER();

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
		DRIVER_MODULE_NAME(nvme, pci),
		NULL
	};

	_fbsd_init_hardware_pci(drivers);
}
