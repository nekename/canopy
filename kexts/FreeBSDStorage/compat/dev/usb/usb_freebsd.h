// The configuration of FreeBSD's USB stack, which all of its sources include. Its boot loader's leaves out what
// the kernel offers to programs, but also makes do without threads.
#pragma once
#include <dev/usb/usb_freebsd_loader.h>

#undef USB_HAVE_MALLOC_WAITOK
#define USB_HAVE_MALLOC_WAITOK 1
#undef USB_HAVE_MSCTEST_DETACH
#define USB_HAVE_MSCTEST_DETACH 1
#undef USB_HAVE_PER_BUS_PROCESS
#define USB_HAVE_PER_BUS_PROCESS 1

// The stack checks which thread it is on.
#include <OS.h>
#undef curthread
#define curthread ((struct thread *)(uintptr_t)find_thread(NULL))
