// The class that PureDarwin's for FreeBSD's network drivers is based on here. Programs such as wpa_supplicant control
// Wi-Fi through its interface as on FreeBSD, with net80211's ioctls and events.
#pragma once

#include <IOKit/network/IOEthernetController.h>
#include <IOKit/network/IOEthernetInterface.h>

class WirelessInterface : public IOEthernetInterface
{
	OSDeclareDefaultStructors(WirelessInterface);

public:
	SInt32 performCommand(IONetworkController *controller, unsigned long command, void *ifnet, void *data) override;
};

class WirelessController : public IOEthernetController
{
	OSDeclareAbstractStructors(WirelessController);

public:
	bool start(IOService *provider) override;
	IONetworkInterface *createInterface() override;

	IONetworkInterface *wireless;
};
