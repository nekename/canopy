// Included before the sources of network adapters and transceivers.
#pragma once

#define NET_EPOCH_ENTER(tracker) ((void)(tracker))
#define NET_EPOCH_EXIT(tracker) ((void)(tracker))
#include <sys/mbuf.h>
#include <sys/mbuf-fbsd.h>
int m_apply(struct mbuf *m, int offset, int length, int (*function)(void *, void *, u_int), void *arg);
#define SYSCTL_OUT_STR(req, string) 0 // no settings can be read
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <net/if_var.h>
#include <net/if_media.h>

// For adapters without an address of their own
static inline void
network_random_address(struct ether_addr *address)
{
	arc4rand(address, sizeof(*address), 0);
	address->octet[0] = (address->octet[0] & ~1) | 2;
}
#define ether_gen_addr_byname(name, address) network_random_address(address)
