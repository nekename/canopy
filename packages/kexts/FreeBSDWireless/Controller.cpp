#include <IOKit/IOLib.h>
#include <net/if.h>
#include <net/if_media.h>
#include <sys/kauth.h>
#include <sys/sockio.h>
#include <sys/systm.h>
#include <sys/vnode.h>
extern "C" {
#include <sys/kern_event.h>
}

#include "pd_fbsd_attach.h"
#include "wireless.h"

// From FreeBSD's <net80211/ieee80211_ioctl.h>
struct ieee80211req {
	char i_name[IFNAMSIZ];
	uint16_t i_type;
	int16_t i_val;
	uint16_t i_len;
	user_addr_t i_data;
};
#define SIOCS80211 _IOW('i', 234, struct ieee80211req)
#define SIOCG80211 _IOWR('i', 235, struct ieee80211req)
#define IEEE80211_IOC_WEPKEY 4
#define IEEE80211_IOC_WPAKEY 19
#define IEEE80211_IOC_AUTHFRAME 119

extern "C" vnode_t vfs_rootvnode(void);

OSDefineMetaClassAndStructors(WirelessInterface, IOEthernetInterface);
OSDefineMetaClassAndAbstractStructors(WirelessController, IOEthernetController);

// net80211 takes its data from the kernel, so that it cannot be given other addresses there.
static int request(IONetworkController *controller, struct ieee80211req *req, bool set)
{
	struct wireless_request request = { req->i_type, req->i_val, req->i_len, nullptr };
	uint16_t length = req->i_len;
	int error = 0;

	if ((set || req->i_type == IEEE80211_IOC_WEPKEY || req->i_type == IEEE80211_IOC_WPAKEY ||
	        req->i_type == IEEE80211_IOC_AUTHFRAME) &&
	    !kauth_cred_issuser(kauth_cred_get()))
		return EPERM;
	if (length && req->i_data) {
		request.data = IOMallocZeroData(length);
		error = copyin(req->i_data, request.data, length);
	}
	if (!error)
		error = wireless_request(controller, &request, set);
	if (!error && !set) {
		req->i_val = request.value;
		req->i_len = request.length;
		if (request.data)
			error = copyout(request.data, req->i_data, min(length, request.length));
	}
	if (request.data)
		IOFreeData(request.data, length);
	return error;
}

SInt32 WirelessInterface::performCommand(IONetworkController *controller, unsigned long command, void *ifnet, void *data)
{
	struct ifmediareq *media = (struct ifmediareq *)data;
	int error;

	switch (command) {
	case SIOCS80211:
	case SIOCG80211:
		return request(controller, (struct ieee80211req *)data, command == SIOCS80211);
	case SIOCGIFMEDIA:
		error = wireless_get_media(controller, &media->ifm_current, &media->ifm_mask, &media->ifm_status,
		    &media->ifm_active);
		// Only list the current one, as the speed is not chosen by hand.
		if (!error && media->ifm_count > 0 && media->ifm_ulist)
			error = copyout(&media->ifm_current, (user_addr_t)media->ifm_ulist, sizeof(int));
		media->ifm_count = 1;
		return error;
	case SIOCSIFMEDIA:
		return wireless_set_media(controller, ((struct ifreq *)data)->ifr_media);
	}
	return IOEthernetInterface::performCommand(controller, command, ifnet, data);
}

// On FreeBSD, these are routing messages, whose numbers XNU uses for others.
static void event(void *controller, int type, const void *data, size_t length)
{
	static u_int32_t vendor;
	struct kev_msg message = {};
	IONetworkInterface *interface = ((WirelessController *)controller)->wireless;
	u_int32_t index;

	if (!interface || !interface->getIfnet() ||
	    (!vendor && kev_vendor_code_find("org.freebsd.net80211", &vendor) != 0))
		return;
	index = ifnet_index(interface->getIfnet());
	message.vendor_code = vendor;
	message.kev_class = 1;
	message.kev_subclass = 1;
	message.event_code = type;
	message.dv[0].data_ptr = &index;
	message.dv[0].data_length = sizeof(index);
	message.dv[1].data_ptr = (void *)data;
	message.dv[1].data_length = (u_int32_t)length;
	kev_msg_post(&message);
}

// The drivers read their firmware while attaching, with locks held that those for disks also need.
bool WirelessController::start(IOService *provider)
{
	vnode_t root;

	while (!(root = vfs_rootvnode()))
		IOSleep(100);
	vnode_put(root);
	pd_fbsd_wlan_event = event;
	return IOEthernetController::start(provider);
}

IONetworkInterface *WirelessController::createInterface()
{
	WirelessInterface *interface = new WirelessInterface;

	if (interface && !interface->init(this))
		OSSafeReleaseNULL(interface);
	wireless = interface;
	return interface;
}
