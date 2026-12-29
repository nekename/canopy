// Included before every FreeBSD storage source: the parts of FreeBSD 14's kernel interface that the
// compatibility layer, written for network drivers, leaves out.
#pragma once

typedef __SIZE_TYPE__ __size_t;
typedef __UINTPTR_TYPE__ __uintptr_t;
typedef unsigned char __uint8_t;
typedef unsigned short __uint16_t;
typedef unsigned int __uint32_t;
typedef unsigned long __uint64_t;
typedef int __int32_t;
typedef long __int64_t;
typedef long long sbintime_t;
#define __result_use_check __attribute__((__warn_unused_result__))
#define __diagused __attribute__((__unused__))

#include <sys/param.h>
#include <sys/kernel.h>
#include <sys/malloc.h>
#include <sys/systm.h>
#include <sys/mutex.h>
#include <sys/bus.h>
#include <sys/smp.h>
#include <machine/bus.h>
#include <sys/bus_dma.h>
#include <sys/sysctl.h>
#include <vm/vm.h>
#include <dev/pci/pcireg.h>
#include <dev/pci/pcivar.h>

// The layer runs module event handlers only for code that asks for LinuxKPI's variant.
#define PD_LINUXKPI
#include <sys/module.h>
#undef PD_LINUXKPI

typedef unsigned long vm_size_t;
typedef unsigned long vm_pindex_t;
typedef long long vm_ooffset_t;
typedef char vm_memattr_t;
typedef struct vm_page *vm_page_t;
typedef int cpusetid_t;
typedef uint64_t uoff_t;

struct bintime {
	time_t sec;
	uint64_t frac;
};

#define SPECNAMELEN 255
unsigned long storage_physical_pages(void);
#define physmem storage_physical_pages()
#define maxphys (1024 * 1024ul)
#define DEV_BSIZE 512
#define SCHEDULER_STOPPED() 0
#define dumping 0
#define securelevel_gt(cred, level) 0
#define device_is_suspended(dev) 0
#define config_intrhook_drain(hook) ((void)(hook))
#define devclass_get_devices(class, list, count) ENXIO
#define tsleep(chan, pri, wmesg, timo) msleep(chan, NULL, pri, wmesg, timo)
#define mtx_padalign mtx
#define PRIBIO 16
#define PI_DISK 0
#define INTR_TYPE_MISC 16
#define INTR_TYPE_BIO 256

// One processor and one memory domain, like the layer.
#define MAXMEMDOM 1
#define vm_ndomains 1
#define smp_threads_per_core 1
#define CPU_FFS(set) 1
#define pcpu_find(cpu) (&(struct { int pc_domain; }){ 0 })
#define bus_get_domain(dev, domain) ((void)(dev), *(domain) = 0, 0)
#define bus_dma_tag_set_domain(tag, domain) 0
#define malloc_domainset(size, type, domain, flags) malloc(size, type, flags)
#define mallocarray(n, size, type, flags) malloc((size_t)(n) * (size), type, flags)

#define SBT_1S ((sbintime_t)1 << 32)
#define SBT_1MS (SBT_1S / 1000)
#define SBT_1US (SBT_1S / 1000000)
#define SBT_MAX 0x7fffffffffffffffLL
#define C_PREL(x) 0
#define sbttoticks(sbt) ((int)max(1, ((sbt) * hz) >> 32))
static inline sbintime_t
getsbinuptime(void)
{
	bigtime_t now = system_time();

	return ((now / 1000000) << 32) + ((now % 1000000) << 32) / 1000000;
}
#define sbinuptime() getsbinuptime()
#define pause_sbt(wmesg, sbt, pr, flags) pause(wmesg, sbttoticks(sbt))
#define callout_reset_sbt_on(c, sbt, pr, fn, arg, cpu, flags) callout_reset(c, sbttoticks(sbt), fn, arg)
#define callout_schedule_sbt(c, sbt, pr, flags) callout_schedule(c, sbttoticks(sbt))

// Tunables are boot arguments.
int pdos_bootarg_int(const char *name, int def);
#undef TUNABLE_INT_FETCH
#define TUNABLE_INT_FETCH(path, var) (*(var) = pdos_bootarg_int(path, *(var)))
#define TUNABLE_UINT64_FETCH(path, var)

#define pci_get_class(dev) pci_read_config(dev, PCIR_CLASS, 1)
#define pci_get_subclass(dev) pci_read_config(dev, PCIR_SUBCLASS, 1)
#define pci_get_progif(dev) pci_read_config(dev, PCIR_PROGIF, 1)
#define pci_disable_busmaster(dev) \
	pci_write_config(dev, PCIR_COMMAND, pci_read_config(dev, PCIR_COMMAND, 2) & ~PCIM_CMD_BUSMASTEREN, 2)

#define SBUF_NOWAIT 0
#define CTLTYPE_S64 CTLTYPE_QUAD
#define TSENTER()
#define TSEXIT()
#define devctl_notify(system, subsystem, type, data)
#undef SYSCTL_UQUAD
#define SYSCTL_UQUAD(...)

struct memdesc;
int bus_dmamap_load_mem(bus_dma_tag_t tag, bus_dmamap_t map, struct memdesc *mem,
    bus_dmamap_callback_t *callback, void *arg, int flags);
