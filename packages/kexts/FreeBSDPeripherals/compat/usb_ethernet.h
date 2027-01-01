// Has usb_ethernet.c, through which all network adapters create their interfaces, tell network.c about them.
#pragma once

#define if_initname network_if_initname
#define if_free network_if_free
#define ether_ifattach network_ether_ifattach
#define ether_ifdetach network_ether_ifdetach
void network_if_initname(if_t ifp, const char *name, int unit);
void network_if_free(if_t ifp);
void network_ether_ifattach(if_t ifp, const uint8_t *address);
void network_ether_ifdetach(if_t ifp);

// The layer allocates memory for every number that there can be.
#define new_unrhdr(low, high, mutex) (new_unrhdr)(low, 255, mutex)
