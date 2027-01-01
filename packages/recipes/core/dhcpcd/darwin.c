// A plugin that tells dhcpcd about network interfaces that come and go, which Darwin reports as kernel events.
#include <sys/ioctl.h>
#include <sys/kern_event.h>
#include <sys/socket.h>
#include <net/if.h>
#include <stddef.h>
#include <stdio.h>
#include <unistd.h>
#include "dev.h"

static struct dev_dhcpcd dhcpcd;
static int events = -1;

static int
start(void)
{
	struct kev_request links = { KEV_VENDOR_APPLE, KEV_NETWORK_CLASS, KEV_DL_SUBCLASS };

	events = socket(PF_SYSTEM, SOCK_RAW, SYSPROTO_EVENT);
	if (events != -1 && ioctl(events, SIOCSKEVFILT, &links) == -1) {
		close(events);
		events = -1;
	}
	return events;
}

static void
stop(void)
{
	close(events);
	events = -1;
}

static int
handle_device(void *context)
{
	union {
		struct kern_event_msg message;
		char space[1024];
	} event;
	struct net_event_data *link = (struct net_event_data *)event.message.event_data;
	char name[IFNAMSIZ];

	if (recv(events, &event, sizeof(event), 0) <
	    (ssize_t)(offsetof(struct kern_event_msg, event_data) + sizeof(*link)))
		return -1;
	snprintf(name, sizeof(name), "%s%u", link->if_name, link->if_unit);
	if (event.message.event_code == KEV_DL_IF_ATTACHED)
		return dhcpcd.handle_interface(context, 1, name);
	if (event.message.event_code == KEV_DL_IF_DETACHED)
		return dhcpcd.handle_interface(context, -1, name);
	return 0;
}

static int
initialised(const char *name)
{
	return 1;
}

static int
listening(void)
{
	return events != -1;
}

int
dev_init(struct dev *dev, const struct dev_dhcpcd *functions)
{
	*dev = (struct dev){ "darwin", initialised, listening, handle_device, start, stop };
	dhcpcd = *functions;
	return 0;
}
