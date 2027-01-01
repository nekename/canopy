// What hidapi takes from FreeBSD's headers
#pragma once

#include <fcntl.h>
#include <unistd.h>

// Darwin has no names for these sysctls.
#define CTL_SYSCTL 0
#define CTL_SYSCTL_NAME 1
#define CTL_SYSCTL_NEXTNOSKIP 2 // CTL_SYSCTL_NEXT, see the patch

// From FreeBSD's <dev/evdev/input.h>
#define BUS_USB 0x03
#define BUS_BLUETOOTH 0x05
#define BUS_VIRTUAL 0x06
#define BUS_I2C 0x18
#define BUS_SPI 0x1c

static inline int pipe2(int ends[2], int flags)
{
	if (pipe(ends) < 0)
		return -1;
	for (int i = 0; i < 2; i++) {
		if (flags & O_CLOEXEC)
			fcntl(ends[i], F_SETFD, FD_CLOEXEC);
		fcntl(ends[i], F_SETFL, flags & O_NONBLOCK);
	}
	return 0;
}
