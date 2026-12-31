// Included before every FreeBSD network source: what the compatibility layer lacks.
#pragma once

#include <sys/param.h>
#include <sys/kernel.h>
#include <sys/systm.h>
#include <sys/bus.h>
#include <sys/rman.h>
#include <sys/mbuf.h>
#include <sys/socket.h>
#include <sys/sysctl.h>
#include <sys/syslog.h>
#include <net/ethernet.h>
#include <net/if.h>
#include <net/if_var.h>
#include <net/if_media.h>
#include <net/if_vlan_var.h>
#include <dev/pci/pcireg.h>
#include <dev/pci/pcivar.h>

// Handlers of settings are compiled, but never called.
#define sysctl_oid network_sysctl_oid
struct sysctl_oid {
	void *oid_arg1;
	intmax_t oid_arg2;
};
#define sysctl_req network_sysctl_req
struct sysctl_req {
	void *oldptr, *newptr;
};
#undef SYSCTL_HANDLER_ARGS
#define SYSCTL_HANDLER_ARGS struct sysctl_oid *oidp, void *arg1, int arg2, struct sysctl_req *req

// What PureDarwin found missing for its copies of these drivers
#include <pd_iflib_shims.h>
#include <PDFBSDaq/pd_aq_compat.h>
#include <PDFBSDigc/pd_igc_compat.h>
#include <PDFBSDix/pd_ix_compat.h>
#include <PDFBSDre/pd_re_compat.h>

#include "../../include/freebsd-time.h"

#undef mtx_assert
#define mtx_assert(mutex, what) ((void)0)
#define device_log(dev, priority, ...) device_printf(dev, __VA_ARGS__)
#define PCI_POWERSTATE_D3_HOT PCI_POWERSTATE_D3
#define IPPROTO_SCTP 132
typedef void iflladdr_event_handler_t(void *, struct ifnet *);
EVENTHANDLER_DECLARE(iflladdr_event, iflladdr_event_handler_t *);
#define bitcount32(value) __builtin_popcount(value)
#define atomic_swap_32(ptr, value) atomic_swap_int(ptr, value)
#define atomic_cmpset_rel_32(ptr, old, new) atomic_cmpset_32(ptr, old, new)

// The layer's iflib never calls these methods, which prepare for sleep and list virtual functions.
#define ID_ifdi_power_prepare ID_other
#define ID_ifdi_vf_status ID_other
#include <net/if_vf_status.h>
#define if_vf_status_alloc(count) NULL
#define if_vf_status_free(status) ((void)0)
#define if_vf_status_add_extension(...) NULL
#define if_vf_extension_set_bool(...) ((void)0)
#define if_vf_extension_set_number(...) ((void)0)
enum iflib_power_event { IFLIB_POWER_DETACH, IFLIB_POWER_SUSPEND, IFLIB_POWER_SHUTDOWN };

#define pcie_get_max_completion_timeout(dev) (50 * 1000) // the default, in microseconds
static inline int
pcie_wait_for_pending_transactions(device_t dev, int milliseconds)
{
	int cap;

	if (pci_find_cap(dev, PCIY_EXPRESS, &cap) != 0)
		return (1);
	while (pci_read_config(dev, cap + PCIER_DEVICE_STA, 2) & PCIEM_STA_TRANSACTION_PND) {
		if (milliseconds-- <= 0)
			return (0);
		DELAY(1000);
	}
	return (1);
}

// For devices without an address of their own
static inline void
network_random_address(void *address)
{
	uint8_t *bytes = address;

	arc4rand(bytes, ETHER_ADDR_LEN, 0);
	bytes[0] = (bytes[0] & ~1) | 2;
}
#undef ether_gen_addr
#define ether_gen_addr(ifp, address) network_random_address(address)
#define ether_gen_addr_byname(name, address) network_random_address(address)

struct sctphdr {
	uint32_t fields[3];
};
#define atomic_clear_32(ptr, bits) __atomic_fetch_and(ptr, ~(bits), __ATOMIC_SEQ_CST)
#define atomic_testandset_32(ptr, bit) ((__atomic_fetch_or(ptr, 1u << (bit), __ATOMIC_SEQ_CST) >> (bit)) & 1)
#define device_print_prettyname(dev) device_printf(dev, "%s", "")
#define realloc(ptr, size, type, flags) (realloc)(ptr, size)
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));

// The layer deletes a card's ports without telling the driver, which would only free some memory.
#define ID_bus_child_deleted ID_other
#define DEVICE_UNIT_ANY (-1)
#define bus_attach_children(dev) bus_generic_attach(dev)
#define device_set_descf(dev, format, ...) device_set_desc(dev, format)
#define gone_in(major, ...)
#define bpf_mtap_if(ifp, m)
#define ether_bpf_mtap_if(ifp, m)
// Drivers can only see their own device.
#define is_pci_device(dev) 0
#define devclass_find(name) NULL
#define devclass_get_devices(class, list, count) ((void)(list), (void)(count), ENXIO)
#define devclass_get_device(class, unit) NULL
#define devclass_get_maxunit(class) 0
static inline u_short
in_addword(u_short a, u_short b)
{
	uint32_t sum = a + b;

	return (sum + (sum >> 16));
}

#ifdef NETWORK_NO_TICKS
#undef ticks
#endif
