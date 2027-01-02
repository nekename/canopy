// Included before every FreeBSD source here: the parts of FreeBSD 15's kernel interface that the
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
typedef __PTRDIFF_TYPE__ __ptrdiff_t;
#define __result_use_check __attribute__((__warn_unused_result__))
#define __diagused __attribute__((__unused__))

#include <sys/param.h>
#include <sys/endian.h>
#include <sys/kernel.h>
#include <sys/malloc.h>
#include <sys/systm.h>
#include <sys/mutex.h>
#include <sys/bus.h>
#include <sys/smp.h>
#include <machine/bus.h>
#include <sys/bus_dma.h>
#include <sys/sysctl.h>
#include <sys/taskqueue.h>
#include <sys/condvar.h>
#include <sys/ctype.h>
#include <sys/eventhandler.h>
#include <vm/vm.h>
#include <dev/pci/pcireg.h>
#include <dev/pci/pcivar.h>

// The layer runs module event handlers, and has all of sx(9), only for code that asks for LinuxKPI's variant.
#define PD_LINUXKPI
#include <sys/module.h>
#include <sys/sx.h>
#undef PD_LINUXKPI
#include <sys/kobj.h>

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

// The kernel has none.
#define abs(value) __builtin_abs(value)
#define SPECNAMELEN 255
unsigned long compat_physical_pages(void);
#define physmem compat_physical_pages()
#define maxphys (1024 * 1024ul)
#define DEV_BSIZE 512
#define LONG_BIT 64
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
#define PI_SWI(x) 0
#define SWI_NET 0
#define SWI_CAMBIO 0
#define PI_DULL 0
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

#include "../../include/freebsd-time.h"

// Tunables are boot arguments.
int pdos_bootarg_int(const char *name, int def);
#undef TUNABLE_INT_FETCH
#define TUNABLE_INT_FETCH(path, var) (*(var) = pdos_bootarg_int(path, *(var)))
#define TUNABLE_UINT64_FETCH(path, var)
#define TUNABLE_ULONG_FETCH(path, var)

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
#define sysctl_oid compat_sysctl_oid
struct sysctl_oid {
	void *oid_arg1;
	intmax_t oid_arg2;
};
#define sysctl_req compat_sysctl_req
struct sysctl_req {
	void *newptr;
	size_t newlen, newidx;
};
#undef SYSCTL_HANDLER_ARGS
#define SYSCTL_HANDLER_ARGS struct sysctl_oid *oidp, void *arg1, int arg2, struct sysctl_req *req
#undef SYSCTL_UQUAD
#define SYSCTL_UQUAD(...)

struct memdesc;
struct bio;
int bus_dmamap_load_bio(bus_dma_tag_t tag, bus_dmamap_t map, struct bio *bio,
    bus_dmamap_callback_t *callback, void *arg, int flags);
int bus_dmamap_load_mem(bus_dma_tag_t tag, bus_dmamap_t map, struct memdesc *mem,
    bus_dmamap_callback_t *callback, void *arg, int flags);

#define __read_mostly
#define rebooting 0
#define INTR_ENTROPY 0
#define DFLTPHYS (64 * 1024)
#define SI_SUB_TUNABLES 0x0700000
#define SI_SUB_INT_CONFIG_HOOKS 0xa800000
#define FEATURE(name, description)
#define __PDSET_cam_xpt_xport_set "cam_xport"
#define __PDSET_cam_xpt_proto_set "cam_proto"
#define __PDSET_kbddriver_set "kbd_driver"
#define THREAD_NO_SLEEPING()
#define THREAD_SLEEPING_OK()
#define btoc(x) (((unsigned long)(x) + PAGE_MASK) >> PAGE_SHIFT)
#define ctob(x) ((unsigned long)(x) << PAGE_SHIFT)
#define microtime(tv) getmicrouptime(tv)
typedef void callout_func_t(void *);
#define callout_deactivate(c)
static inline void
binuptime(struct bintime *bt)
{
	sbintime_t now = getsbinuptime();

	bt->sec = now >> 32;
	bt->frac = (uint64_t)now << 32;
}

// There are no device hints, or settings for lists of quirks.
#define testenv(name) 0
#define kern_getenv(name) NULL
#define resource_find_dev(anchor, name, unit, key, value) ENOENT
#define resource_find_match(...) ENOENT
#define resource_string_value(name, unit, key, value) ENOENT

// I/O Kit waits for the root disk to appear.
struct root_hold_token {
	int unused;
};
#define root_mount_hold_token(name, token)
#define root_mount_rel(token)

struct intr_config_hook;
#define config_intrhook_oneshot(func, arg) (func)(arg)
void device_set_descf(device_t dev, const char *format, ...);
#define device_disable(dev)
typedef enum { DS_NOTPRESENT = 10, DS_ATTACHED = 30 } device_state_t;
device_state_t device_get_state(device_t dev);
int device_probe(device_t dev);
device_t device_find_child(device_t dev, const char *name, int unit);
int device_probe_and_attach(device_t dev);
int compat_attach_children(device_t dev);
device_t compat_attaching_child(void);
#define bus_generic_attach(dev) compat_attach_children(dev)
#define bus_attach_children(dev) compat_attach_children(dev)
int compat_detach_children(device_t dev);
#define bus_detach_children(dev) compat_detach_children(dev)
#define bus_generic_detach device_delete_children // the layer's version only works before a device detaches
#define bus_activate_resource(dev, r) 0 // the layer maps registers when it allocates them
#define rman_get_type(r) ((r)->r_type)
#define DEVICE_UNIT_ANY (-1)
#define BUS_IVARS_PRIVATE 0
#define device_quiet(dev)
int device_delete_children(device_t dev);
#define bus_dma_iommu_set_buswide(dev) 0
#define SYSCTL_ADD_NODE_WITH_LABEL(...) NULL
#define SYSCTL_ADD_COUNTER_U64(...)
#define BUS_DMA_NOCACHE 0 // x86 keeps caches coherent with DMA

// Callers may leave out the result.
#define pci_find_cap(dev, capability, result) \
	pci_find_cap(dev, capability, (result) != NULL ? (result) : &(int){ 0 })
int pci_find_next_cap(device_t dev, int capability, int start, int *result);
#define pci_msix_pba_bar(dev) pci_msix_table_bar(dev) // drivers only map it, and need not
#define round_page(x) (((unsigned long)(x) + PAGE_MASK) & ~(unsigned long)PAGE_MASK)

struct proc;
int kproc_kthread_add(void (*func)(void *), void *arg, struct proc **proc, struct thread **thread, int flags,
    int pages, const char *process, const char *format, ...);

#include <sys/sbuf.h>
#define sbuf_hexdump(...)
void sbuf_putbuf(struct sbuf *sb);
int sbuf_printf_drain(void *arg, const char *data, int length);
char *strsep(char **string, const char *delimiters);
unsigned long strtoul(const char *string, char **end, int base);
u_quad_t strtouq(const char *string, char **end, int base);
void *bsearch(const void *key, const void *base, size_t count, size_t size,
    int (*compare)(const void *, const void *));

#include <sys/conf.h>

struct cam_path;

union ccb;
int bus_dmamap_load_ccb(bus_dma_tag_t tag, bus_dmamap_t map, union ccb *ccb,
    bus_dmamap_callback_t *callback, void *arg, int flags);

// Collections of DMA tag parameters. Each BD_ macro sets one of them.
typedef struct {
	bus_dma_tag_t parent;
	bus_size_t alignment, maxsize, maxsegsize;
	bus_addr_t boundary, lowaddr, highaddr;
	int nsegments, flags;
	bus_dma_lock_t *lockfunc;
	void *lockfuncarg;
} bus_dma_template_t;

#define BD_PARENT(value) template_->parent = (value)
#define BD_ALIGNMENT(value) template_->alignment = (value)
#define BD_BOUNDARY(value) template_->boundary = (value)
#define BD_LOWADDR(value) template_->lowaddr = (value)
#define BD_HIGHADDR(value) template_->highaddr = (value)
#define BD_MAXSIZE(value) template_->maxsize = (value)
#define BD_NSEGMENTS(value) template_->nsegments = (value)
#define BD_MAXSEGSIZE(value) template_->maxsegsize = (value)
#define BD_FLAGS(value) template_->flags = (value)
#define BD_LOCKFUNC(value) template_->lockfunc = (value)
#define BD_LOCKFUNCARG(value) template_->lockfuncarg = (value)
#define BUS_DMA_TEMPLATE_FILL(template, ...) \
	do { \
		bus_dma_template_t *template_ = (template); \
		__VA_ARGS__; \
	} while (0)
#define bus_dma_template_init(template, dma_parent) \
	(*(template) = (bus_dma_template_t){ .parent = (dma_parent), .alignment = 1, \
	    .maxsize = BUS_SPACE_MAXSIZE, .maxsegsize = BUS_SPACE_MAXSIZE, .lowaddr = BUS_SPACE_MAXADDR, \
	    .highaddr = BUS_SPACE_MAXADDR, .nsegments = BUS_SPACE_UNRESTRICTED })
#define bus_dma_template_tag(t, tag) \
	bus_dma_tag_create((t)->parent, (t)->alignment, (t)->boundary, (t)->lowaddr, (t)->highaddr, NULL, \
	    NULL, (t)->maxsize, (t)->nsegments, (t)->maxsegsize, (t)->flags, (t)->lockfunc, \
	    (t)->lockfuncarg, tag)

#define PUSER 0
#define PPAUSE 0
#define INTR_TYPE_CAM 256
#define ENOIOCTL ENOTTY
#define PCPU_GET(member) 0
// Zero means no timeout.
#define msleep_sbt(chan, mtx, pri, wmesg, sbt, pr, flags) \
	msleep(chan, mtx, pri, wmesg, (sbt) == 0 ? 0 : sbttoticks(sbt))
#define sbintime_getsec(sbt) ((sbt) >> 32)
#define getmicrotime(tv) getmicrouptime(tv)
#define resource_long_value(name, unit, key, value) ENOENT
#define pci_disable_io(dev, space) 0
#define omin(a, b) MIN(a, b)
long strtol(const char *string, char **end, int base);
#define TUNABLE_STR_FETCH(path, var, size) 0
#define kproc_exit(code) kthread_exit()
#define kproc_create(func, arg, proc, flags, pages, ...) \
	kproc_kthread_add(func, arg, NULL, (struct thread **)(proc), flags, pages, "disk", __VA_ARGS__)
#define hexdump(...)
#define MTX_NOWITNESS 0
#define resettodr()
#define validbcd(bcd) ((bcd) < 0xa0 && ((bcd) & 0xf) < 0xa)

void pd_bus_dma_tag_parameters(bus_dma_tag_t tag, bus_dma_tag_t *parent, bus_size_t *alignment,
    bus_addr_t *boundary, bus_addr_t *lowaddr, bus_addr_t *highaddr, bus_size_t *maxsize, int *nsegments,
    bus_size_t *maxsegsize, int *flags);
#define bus_dma_template_clone(t, tag) \
	((t)->lockfunc = NULL, (t)->lockfuncarg = NULL, \
	    pd_bus_dma_tag_parameters(tag, &(t)->parent, &(t)->alignment, &(t)->boundary, &(t)->lowaddr, \
	    &(t)->highaddr, &(t)->maxsize, &(t)->nsegments, &(t)->maxsegsize, &(t)->flags))

struct thread {
	int td_no_sleeping, td_critnest, td_file;
	long td_retval[2];
	struct proc *td_proc;
};
#undef curthread
#define curthread (&(struct thread){ 0 })

#define __FreeBSD__ 15
#define KERNEL_PANICKED() 0
#define PCI_MAXMAPS_0 6
#define pci_cfg_restore(dev, info)
#define bus_get_resource_start(dev, type, id) ((type) == SYS_RES_IRQ ? (id) == 0 ? 1 : 12 : 0) // PS/2's
#define TUNABLE_INT64(path, var)
#define SYSCTL_IN(req, data, length) EPERM
#define realloc(data, size, type, flags) realloc(data, size)
#define bin2bcd(value) (((value) / 10 << 4) | (value) % 10)
#define ZERO_REGION_SIZE (64 * 1024)
extern const void *zero_region;
static inline struct timeval
sbttotv(sbintime_t sbt)
{
	return ((struct timeval){ sbt >> 32, ((uint64_t)(uint32_t)sbt * 1000000) >> 32 });
}
void getnanotime(struct timespec *ts);

#include "../nodes.h"
#include <sys/priv.h>
#include <sys/signalvar.h>
#define priv_check(td, privilege) (node_privileged() ? 0 : EPERM)
#define IO_NDELAY O_NONBLOCK
// The layer's own copy without checking that the memory is the program's
int pdos_copyin(const void *from, void *to, size_t size);
int pdos_copyout(const void *from, void *to, size_t size);
#undef copyin
#undef copyout
#define copyin pdos_copyin
#define copyout pdos_copyout
#define copyinstr(from, to, size, length) node_copy_string(from, to, size)
#define LA_LOCKED 1
#define cv_timedwait_sig cv_timedwait
// Single values in the memory of the program
#define fueword(from, to) (copyin(from, to, sizeof(long)) == 0 ? 0 : -1)
#define fueword32(from, to) (copyin(from, to, 4) == 0 ? 0 : -1)
#define suword16(to, value) (copyout(&(uint16_t){ value }, to, 2) == 0 ? 0 : -1)
#define suword32(to, value) (copyout(&(uint32_t){ value }, to, 4) == 0 ? 0 : -1)
#define sx_sleep(...) EWOULDBLOCK // nodes.cpp waits instead of the drivers
#undef DEV_MODULE
#define DEV_MODULE(name, handler, arg) \
	static moduledata_t name##_module = { #name, handler, arg }; \
	DECLARE_MODULE(name, name##_module, SI_SUB_DRIVERS, SI_ORDER_MIDDLE)

// Only for requests from programs that no node passes on.
struct proc {
	int p_pid, p_pgid;
	char p_comm[1];
	struct {
		int vm_map;
	} *p_vmspace;
};
typedef int vm_prot_t;
#define VM_PROT_READ 1
#define VM_PROT_WRITE 2
#define vm_fault_hold_pages(...) EFAULT
#define vm_page_unhold_pages(pages, count)
#define curproc ((struct proc *)NULL)

#define bus_topo_lock() mtx_lock(&Giant)
#define bus_topo_unlock() mtx_unlock(&Giant)
#define device_busy(dev)
#define device_unbusy(dev)
#define mstosbt(ms) ((ms) * SBT_1MS)
#define taskqueue_bus taskqueue_thread
#define ulmin(a, b) MIN((unsigned long)(a), (unsigned long)(b))

// What only the USB stack uses.
#define SI_SUB_KICK_SCHEDULER 0xa000000
#define RFHIGHPID 0
#define kthread_suspend_check()
#define kthread_suspend(td, timeout)
#undef sched_prio
#define sched_prio(td, priority)
#define WITNESS_WARN(...)
#define BUS_DMA_KEEP_PG_OFFSET 0 // the USB stack takes the offset from the address that it is given
#define DECLARE_CLASS(name) extern driver_t name
#define strdup(string, type) strdup(string)
device_t compat_find_device(const char *driver, int unit);
#define devclass_get_device(class, unit) ((class) == NULL ? NULL : compat_find_device(((driver_t *)(class))->name, unit))
static inline void *
devclass_get_softc(devclass_t class, int unit)
{
	device_t dev = devclass_get_device(class, unit);

	return (dev == NULL ? NULL : device_get_softc(dev));
}
#define devclass_get_maxunit(class) 64
#define pci_find_device(vendor, device) NULL
#define DEVICE_SUSPEND(dev) compat_call(dev, ID_device_suspend)
#define DEVICE_RESUME(dev) compat_call(dev, ID_device_resume)
int compat_call(device_t dev, int id);
#define BUS_LOCATOR_UEFI "UEFI"
#define bus_generic_get_device_path(...) ENOTSUP
typedef void bus_driver_added_t(device_t dev, driver_t *driver);
typedef int bus_child_location_t(device_t dev, device_t child, struct sbuf *sb);
typedef int bus_child_pnpinfo_t(device_t dev, device_t child, struct sbuf *sb);
typedef int bus_get_device_path_t(device_t dev, device_t child, const char *locator, struct sbuf *sb);

// What only input devices use.
#define bitcount(value) __builtin_popcount(value)
#define SYSCTL_ADD_U32(...)
#define SYSCTL_ADD_U64(...)
#define microuptime(tv) getmicrouptime(tv)
#define kdb_active 0
#define kern_yield(priority) pause("yield", 1)
#define GIANT_REQUIRED
#define PRIV_KEYBOARD 0
#define qmin(a, b) MIN(a, b)
typedef __int64_t __daddr_t;
#define bus_set_resource(dev, type, id, start, count) 0
#define bus_delete_resource(dev, type, id)
#define X86_BUS_SPACE_IO BUS_SPACE_TAG_IO
#define device_log(dev, level, ...) device_printf(dev, __VA_ARGS__)
#define INTR_TYPE_TTY 1
#define spltty() 0 // Giant does this
#define splx(level) ((void)(level))
#define D_NEEDGIANT 0
#define LOG_NOTICE 5
#define LOG_DEBUG 7
#define tvtohz(tv) ((int)((tv)->tv_sec * hz + (tv)->tv_usec * hz / 1000000) + 1)
typedef long register_t;
#include <KernelExport.h>
#define intr_disable() disable_interrupts()
#define intr_restore(state) restore_interrupts(state)
typedef void device_identify_t(driver_t *driver, device_t parent);
typedef device_t bus_add_child_t(device_t dev, u_int order, const char *name, int unit);
typedef void bus_child_deleted_t(device_t dev, device_t child);
typedef void bus_child_detached_t(device_t dev, device_t child);
#define BUS_ADD_CHILD(dev, order, name, unit) \
	((bus_add_child_t *)compat_method(dev, ID_bus_add_child, NULL))(dev, order, name, unit)
#define device_add_child_ordered(dev, order, name, unit) device_add_child(dev, name, unit)
#define bus_topo_assert()
void compat_identify_children(device_t dev);
#define bus_identify_children(dev) compat_identify_children(dev)
#define bus_delayed_attach_children(dev) compat_attach_children(dev)
void compat_describe(device_t dev); // in sysctls
void compat_forget(device_t dev);
int compat_delete_child(device_t dev, device_t child);
#define device_delete_child(dev, child) compat_delete_child(dev, child)
// Drivers only compare classes of devices, and each class here has one driver.
driver_t *compat_driver(const char *name);
#define devclass_find(name) ((devclass_t)compat_driver(name))
#define device_get_devclass(dev) devclass_find(device_get_name(dev))
#define taskqueue_swi_giant taskqueue_thread
// Input devices only lock these exclusively, and the layer's version needs a real curthread.
#undef sx_unlock
#define sx_unlock(lock) sx_xunlock(lock)

// The layer uses Haiku's error numbers, which are negative. CAM combines FreeBSD's with flags.
static inline int
compat_error(int error)
{
	switch (error) {
	case EWOULDBLOCK:
	case ETIMEDOUT: // when a sleep ends
		return (35);
	case EBUSY:
		return (16);
	case EFBIG:
		return (27);
	case EINPROGRESS:
		return (36);
	case EINTR:
		return (4);
	case EINVAL:
		return (22);
	case ENOMEM:
		return (12);
	default:
		return (error < -4095 ? 5 : error);
	}
}
static inline int
compat_dmamap_load(bus_dma_tag_t tag, bus_dmamap_t map, void *data, bus_size_t size,
    bus_dmamap_callback_t *callback, void *arg, int flags)
{
	return (compat_error(bus_dmamap_load(tag, map, data, size, callback, arg, flags)));
}
// FreeBSD lets go of Giant while a thread that holds it sleeps. A sleep that gives up Giant itself does so only once.
static inline int
compat_drop_giant(struct mtx *mutex)
{
	int held = mtx_owned(&Giant) ? recursive_lock_get_recursion(&Giant.u.recursive) - (mutex == &Giant) : 0;

	for (int i = 0; i < held; i++)
		mtx_unlock(&Giant);
	return (held);
}
static inline void
compat_pick_up_giant(int held, struct mtx *mutex)
{
	if (held == 0)
		return;
	if (mutex != NULL)
		mtx_unlock(mutex);
	for (int i = 0; i < held; i++)
		mtx_lock(&Giant);
	if (mutex != NULL)
		mtx_lock(mutex);
}
static inline int
compat_timedwait(struct cv *cv, struct mtx *mutex, int timeout)
{
	int held = compat_drop_giant(mutex);
	int error = cv_timedwait(cv, mutex, timeout);

	compat_pick_up_giant(held, mutex);
	return (compat_error(error));
}
static inline void
compat_wait(struct cv *cv, struct mtx *mutex)
{
	int held = compat_drop_giant(mutex);

	cv_wait(cv, mutex);
	compat_pick_up_giant(held, mutex);
}
static inline int
compat_sleep(void *channel, struct mtx *mutex, int priority, const char *name, int timeout)
{
	int held = compat_drop_giant(mutex);
	int error = msleep(channel, mutex, priority, name, timeout);

	compat_pick_up_giant(held, mutex);
	return (compat_error(error));
}
static inline int
compat_pause(const char *name, int timeout)
{
	int held = compat_drop_giant(NULL);
	int error = _pause(name, timeout);

	compat_pick_up_giant(held, NULL);
	return (error);
}
// So does waiting for these locks, whose holders may need Giant. The owner is the curthread of the file that locks.
#undef sx_xlock
#define sx_xlock(lock) do {							\
	if (!sx_try_xlock(lock)) {						\
		int held = compat_drop_giant(NULL);				\
										\
		rw_lock_write_lock(&(lock)->l);					\
		(lock)->sx_lock = (uintptr_t)curthread;				\
		compat_pick_up_giant(held, NULL);				\
	}									\
} while (0)
static inline void
compat_drain(struct taskqueue *queue, struct task *task)
{
	int held = compat_drop_giant(NULL);

	taskqueue_drain(queue, task);
	compat_pick_up_giant(held, NULL);
}
#undef bus_dmamap_load
#undef cv_timedwait
#undef cv_wait
#undef msleep
#undef pause
#define cv_wait compat_wait
#define pause compat_pause
#define taskqueue_drain compat_drain
#define bus_dmamap_load compat_dmamap_load
#define cv_timedwait compat_timedwait
#define msleep compat_sleep
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wmacro-redefined"
#include <sys/sys/errno.h>
#pragma clang diagnostic pop
