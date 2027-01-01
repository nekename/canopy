// The configuration of FreeBSD's USB stack, which all of its sources include, with what Canopy lacks turned off
#pragma once
#include_next <dev/usb/usb_freebsd.h>

#undef USB_HAVE_COMPAT_LINUX
#define USB_HAVE_COMPAT_LINUX 0
#ifndef NETWORK
#undef USB_HAVE_MBUF
#define USB_HAVE_MBUF 0
#endif
#undef USB_HAVE_PF // capturing transfers with tcpdump
#define USB_HAVE_PF 0
#undef USB_HAVE_ROOT_MOUNT_HOLD
#define USB_HAVE_ROOT_MOUNT_HOLD 0
#undef USB_HAVE_ID_SECTION
#define USB_HAVE_ID_SECTION 0

// The stack checks which thread it is on.
#include <OS.h>
#undef curthread
#define curthread ((struct thread *)(uintptr_t)find_thread(NULL))
