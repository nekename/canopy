// The drivers from Linux add themselves to the layer's list when the extension starts.
#include <sys/param.h>
#include <sys/bus.h>
#include <sys/cpuset.h>
#include <sys/socket.h>
#include <sys/sockio.h>
#include <net/if.h>
#include <net/if_var.h>
#include <net/if_media.h>
#include <net/ethernet.h>
#include <net80211/ieee80211_var.h>
#include <net80211/ieee80211_ioctl.h>
#include "pd_fbsd_attach.h"
#include "wireless.h"

void pd_lkpi_init_hardware(void);
void pd_lkpi_skb_limit_dma32(void);

HAIKU_FBSD_WLAN_DRIVERS_GLUE(FreeBSDWireless);
HAIKU_DRIVER_REQUIREMENTS(FBSD_TASKQUEUES | FBSD_WLAN);
NO_HAIKU_FBSD_MII_DRIVER();
NO_HAIKU_REENABLE_INTERRUPTS();

// Interrupts come as messages that no other device shares.
int
HAIKU_CHECK_DISABLE_INTERRUPTS(device_t dev)
{
	return (1);
}

void
__haiku_init_hardware(void)
{
	pd_lkpi_skb_limit_dma32(); // rtw88 needs buffers below 4 GiB.
	pd_lkpi_init_hardware();
}

// Interrupts stay with the processor that they are on.
cpuset_t *cpuset_root;

int
intr_setaffinity(int irq, int mode, const void *mask)
{
	return (0);
}

static int
control(void *controller, u_long command, void *data)
{
	struct ifnet *ifp = pd_fbsd_interface(controller);

	return (ifp == NULL ? ENXIO : ifp->if_ioctl(ifp, command, data));
}

int
wireless_request(void *controller, struct wireless_request *request, int set)
{
	struct ieee80211req req = { .i_type = request->type, .i_val = request->value, .i_len = request->length,
	    .i_data = request->data };
	int error = control(controller, set ? SIOCS80211 : SIOCG80211, &req);

	request->value = req.i_val;
	request->length = req.i_len;
	return (error);
}

int
wireless_get_media(void *controller, int *current, int *mask, int *status, int *active)
{
	struct ifmediareq req = {};
	int error = control(controller, SIOCGIFMEDIA, &req);

	*current = req.ifm_current;
	*mask = req.ifm_mask;
	// The layer's IFM_ACTIVE is Haiku's.
	*status = (req.ifm_status & IFM_AVALID) | ((req.ifm_status & IFM_ACTIVE) ? 2 : 0);
	*active = req.ifm_active;
	return (error);
}

int
wireless_set_media(void *controller, int media)
{
	struct ifreq req = { .ifr_media = media };

	return (control(controller, SIOCSIFMEDIA, &req));
}
