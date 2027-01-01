// Included before virtio's sources: what its network driver needs beyond the compatibility header for FreeBSDPeripherals.
#pragma once

#include "../../FreeBSDPeripherals/compat/freebsd.h"
#include <sys/mbuf.h>
#include <net/if.h>
#include <net/if_var.h>
#include <net/if_media.h>
#include <net/ethernet.h>
#include <netinet/tcp.h>
#include <sys/buf_ring.h>

#define TH_CWR 0x80
#define tcp_get_flags(tcp) ((tcp)->th_flags)

// The kernel does not ask for packets to be joined, so none of this runs.
struct lro_ctrl {
	int unused;
};
#define TCP_LRO_ENTRIES 8
#define lro_nsegs tso_segsz

// Used when a virtual machine has moved to another host
#undef EVENTHANDLER_INVOKE
#define EVENTHANDLER_INVOKE(...)

// There are no packet filters.
#include <net/pfil.h>
#define pfil_head_register(args) NULL
#define pfil_head_unregister(head)
#define pfil_mbuf_in(...) PFIL_PASS

// The driver has one zone, for the headers of outgoing packets. It would create it when its module is loaded, for
// which the layer has no event.
typedef struct uma_zone *uma_zone_t;
#define uma_zcreate(...) NULL
#define uma_zdestroy(zone)
#define uma_zone_get_cur(zone) 0
#define uma_zalloc(zone, flags) malloc(sizeof(struct vtnet_tx_header), M_DEVBUF, flags)
#define uma_zfree(zone, item) free(item, M_DEVBUF)

#define drbr_peek(ifp, ring) ((struct mbuf *)buf_ring_peek_clear_sc(ring))
#define drbr_putback(ifp, ring, m) buf_ring_putback_sc(ring, m)
#define drbr_advance(ifp, ring) buf_ring_advance_sc(ring)
#define drbr_empty(ifp, ring) buf_ring_empty(ring)
static inline int
drbr_enqueue(struct ifnet *ifp, struct buf_ring *ring, struct mbuf *m)
{
	int error = buf_ring_enqueue(ring, m);

	if (error != 0)
		m_freem(m);
	return (error);
}
void if_qflush(struct ifnet *ifp);
