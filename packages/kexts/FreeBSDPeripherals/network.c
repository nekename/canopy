// Network adapters on USB: gives their interfaces to I/O Kit. usb_ethernet.c calls these functions.
#include <dev/usb/usb.h>
#include <dev/usb/usbdi.h>
#include <dev/usb/usb_process.h>
#include <dev/usb/net/usb_ethernet.h>
#include <pd_fbsd_attach.h>
#include <pd_fbsd_driver.h>
#include "iokit.h"

void *pd_pci_iokit_device(uint8 bus, uint8 device, uint8 function);

// The layer must not take the interface for that of a network card that attaches at the same time.
void
network_if_initname(if_t ifp, const char *name, int unit)
{
	pd_fbsd_claim_interface(ifp, pd_fbsd_driver_record());
	if_initname(ifp, name, unit);
}

void
network_if_free(if_t ifp)
{
	pd_fbsd_claim_interface(ifp, NULL);
	if_free(ifp);
}

void
network_ether_ifattach(if_t ifp, const uint8_t *address)
{
	device_t dev = ((struct usb_ether *)if_getsoftc(ifp))->ue_dev;

	ether_ifattach(ifp, address);
	ifp->if_l2com = network_found(ifp, compat_controller(pd_pci_iokit_device(pci_get_bus(dev), pci_get_slot(dev),
	    pci_get_function(dev))));
}

void
network_ether_ifdetach(if_t ifp)
{
	if (ifp->if_l2com != NULL)
		network_gone(ifp->if_l2com);
	ether_ifdetach(ifp);
}
