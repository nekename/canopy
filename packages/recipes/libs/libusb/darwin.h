// What FreeBSD's libusb and usbconfig take from its system, included in place of their list of headers
#pragma once

#include <assert.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <poll.h>
#include <pthread.h>
#include <signal.h>
#include <stdarg.h>
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <libkern/OSByteOrder.h>
#include <sys/cdefs.h>
#include <sys/ioctl.h>
#include <sys/queue.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <sys/un.h>

#if __has_include(<sys/eventfd.h>) // usbconfig does without
#include <sys/eventfd.h>
#endif
#include "attributes.h"

#define le16toh(x) OSSwapLittleToHostInt16(x)
#define le32toh(x) OSSwapLittleToHostInt32(x)
#define htole16(x) OSSwapHostToLittleInt16(x)
#define INFTIM (-1)
// Conditions always wait by this clock here, and libusb reads the other one only to wait.
#undef CLOCK_MONOTONIC
#define CLOCK_MONOTONIC CLOCK_REALTIME
#define pthread_condattr_setclock(attributes, clock) 0
// Mutexes report errors by default on FreeBSD. libusb locks one twice when a device is gone, and would wait forever.
#define pthread_mutex_init(mutex, attributes) (*(mutex) = (pthread_mutex_t)PTHREAD_ERRORCHECK_MUTEX_INITIALIZER, 0)
#define nitems(x) (sizeof(x) / sizeof((x)[0]))
#define _PATH_LOCALBASE "/usr/local"

// FreeBSD's kernel and devd tell programs about new devices through these. Without them, libusb looks every 4 seconds.
#define SOCK_NONBLOCK 0
#define modfind(name) (-1)
#define kldload(name)
#define NETLINK_GENERIC 0
#define NETLINK_ADD_MEMBERSHIP 0
#define SOL_NETLINK 0
#define NLMSG_ERROR 0
struct nlmsghdr {
	int nlmsg_type;
};
struct snl_state {
	int fd;
};
struct snl_attr_parser {
	int type;
	size_t off;
	void *cb;
};
enum { NLSE_ATTR_SYSTEM, NLSE_ATTR_SUBSYSTEM, NLSE_ATTR_TYPE, NLSE_ATTR_DATA };
#define snl_attr_get_string NULL
#define SNL_DECLARE_GENL_PARSER(name, attributes) static const int name
#define snl_init(state, family) false
#define snl_get_genl_mcast_group(state, family, group, size) 0
#define snl_read_message(state) NULL
#define snl_parse_nlmsg(state, header, parser, event) ((void)(parser), false)
