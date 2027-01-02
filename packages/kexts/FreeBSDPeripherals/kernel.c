// The parts of FreeBSD's kernel, other than disks, that the drivers need and the compatibility layer
// leaves out.
#include <sys/param.h>
#include <sys/kthread.h>
#include <sys/rman.h>
#include <sys/sbuf.h>
#include <machine/stdarg.h>
#include <shared.h>
#include "iokit.h"

device_method_signature_t resolve_device_method(driver_t *driver, int id);

int
rman_init(struct rman *rm)
{
	return (0);
}

int
rman_fini(struct rman *rm)
{
	return (0);
}

int
rman_manage_region(struct rman *rm, rman_res_t start, rman_res_t end)
{
	return (0);
}

// Buses give each child its own registers, so there are no conflicts to look for.
struct resource *
rman_reserve_resource(struct rman *rm, rman_res_t start, rman_res_t end, rman_res_t count, u_int flags,
    device_t dev)
{
	struct resource *r = malloc(sizeof(*r), M_TEMP, M_NOWAIT | M_ZERO);

	if (r == NULL)
		return (NULL);
	r->r_type = SYS_RES_MEMORY;
	r->r_bushandle = start;
	r->r_mapped_area = -2;
	r->r_size = count;
	return (r);
}

int
rman_release_resource(struct resource *r)
{
	free(r, M_TEMP);
	return (0);
}

void
kobj_error_method(void)
{
}

kobjop_t
compat_method(device_t dev, int id, kobjop_t otherwise)
{
	device_method_signature_t method = NULL;

	if (dev->driver != NULL)
		method = resolve_device_method(dev->driver, id);
	return (method != NULL ? (kobjop_t)method : otherwise);
}

int
compat_call(device_t dev, int id)
{
	int (*method)(device_t) = (int (*)(device_t))compat_method(dev, id, NULL);

	return (method != NULL ? method(dev) : ENXIO);
}

device_state_t
device_get_state(device_t dev)
{
	return (device_is_attached(dev) ? DS_ATTACHED : DS_NOTPRESENT);
}

// Devices on drivers' own buses, in the places that their numbers allow. Each driver counts its devices from 0, as on
// FreeBSD, since the numbers are in the names of nodes. Others keep the layer's, which are unique but arbitrary.
static device_t numbered[256];
static struct mtx numbered_lock; // not Giant, as the USB stack looks for devices with locks held that come after that

static void
numbers_init(void *unused)
{
	mtx_init(&numbered_lock, "device numbers", NULL, MTX_DEF);
}
SYSINIT(numbers, SI_SUB_LOCK, SI_ORDER_ANY, numbers_init, NULL);

static device_t
find_device_locked(const char *driver, int unit)
{
	for (int i = 0; i < nitems(numbered); i++) {
		if (numbered[i] != NULL && numbered[i]->unit == unit &&
		    strcmp(numbered[i]->driver->name, driver) == 0)
			return (numbered[i]);
	}
	return (NULL);
}

device_t
compat_find_device(const char *driver, int unit)
{
	device_t found;

	mtx_lock(&numbered_lock);
	found = find_device_locked(driver, unit);
	mtx_unlock(&numbered_lock);
	return (found);
}

static void
number_device(device_t dev)
{
	int unit = 0, free = -1;

	mtx_lock(&numbered_lock);
	for (int i = 0; i < nitems(numbered); i++) {
		if (numbered[i] == dev) {
			mtx_unlock(&numbered_lock);
			return;
		}
		if (numbered[i] == NULL)
			free = i;
	}
	while (find_device_locked(dev->driver->name, unit) != NULL)
		unit++;
	if (free != -1) {
		dev->unit = unit;
		snprintf(dev->nameunit, sizeof(dev->nameunit), "%s%d", dev->driver->name, unit);
		numbered[free] = dev;
	}
	mtx_unlock(&numbered_lock);
}

static void
forget_number(device_t dev)
{
	mtx_lock(&numbered_lock);
	for (int i = 0; i < nitems(numbered); i++) {
		if (numbered[i] == dev)
			numbered[i] = NULL;
	}
	mtx_unlock(&numbered_lock);
}

int
device_probe(device_t dev)
{
	driver_t *driver = __haiku_select_miibus_driver(dev);

	if (driver == NULL || device_set_driver(dev, driver) != 0)
		return (ENXIO);
	strlcpy(dev->device_name, driver->name, sizeof(dev->device_name));
	number_device(dev);
	// Again, as what the driver kept went with the data that it had while it was being chosen.
	dev->methods.device_probe(dev);
	return (0);
}

// The devices on drivers' own buses that are attaching. Attaching one can add and attach others.
struct attaching {
	thread_id thread;
	device_t child;
	LIST_ENTRY(attaching) link;
};
static LIST_HEAD(, attaching) attaching = LIST_HEAD_INITIALIZER(attaching); // changed with Giant held

device_t
compat_attaching_child(void)
{
	struct attaching *a;
	device_t child = NULL;

	mtx_lock(&Giant);
	LIST_FOREACH(a, &attaching, link) {
		if (a->thread == find_thread(NULL)) {
			child = a->child;
			break;
		}
	}
	mtx_unlock(&Giant);
	return (child);
}

// The extensions whose devices have nodes have others.
__attribute__((weak)) void
compat_describe(device_t dev)
{
}

__attribute__((weak)) void
compat_forget(device_t dev)
{
}

int
device_probe_and_attach(device_t dev)
{
	struct attaching this = { .thread = find_thread(NULL), .child = dev };
	int error;

	if (device_is_attached(dev))
		return (0);
	if (dev->driver == NULL && (error = device_probe(dev)) != 0)
		return (error);
	number_device(dev);
	compat_describe(dev);
	mtx_lock(&Giant);
	LIST_INSERT_HEAD(&attaching, &this, link);
	error = device_attach(dev);
	LIST_REMOVE(&this, link);
	mtx_unlock(&Giant);
	return (error);
}

// The layer's version attaches devices again if they were attached already.
int
compat_attach_children(device_t dev)
{
	device_t *children;
	int count, error;

	error = device_get_children(dev, &children, &count);
	for (int i = 0; error == 0 && i < count; i++)
		device_probe_and_attach(children[i]);
	free(children, M_TEMP);
	return (error);
}

// Drivers only ask whether a device has a method of its own.
kobj_method_t *
kobj_lookup_method(void *dev, kobj_method_t **cache, kobjop_desc_t desc)
{
	static kobj_method_t own;

	return (compat_method(dev, desc->id, NULL) != NULL ? &own : &desc->deflt);
}

device_t
device_find_child(device_t dev, const char *name, int unit)
{
	device_t *children, found = NULL;
	int count;

	if (device_get_children(dev, &children, &count) != 0)
		return (NULL);
	for (int i = 0; found == NULL && i < count; i++) {
		if (strcmp(device_get_name(children[i]), name) == 0 &&
		    (unit == -1 || device_get_unit(children[i]) == unit))
			found = children[i];
	}
	free(children, M_TEMP);
	return (found);
}

// The layer's versions do not tell the bus.
static int
detach_child(device_t dev, device_t child)
{
	bus_child_detached_t *detached = (bus_child_detached_t *)compat_method(dev, ID_bus_child_detached, NULL);
	int error;

	if (!device_is_attached(child))
		return (0);
	error = device_detach(child);
	if (error == 0 && detached != NULL)
		detached(dev, child);
	return (error);
}

int
compat_delete_child(device_t dev, device_t child)
{
	bus_child_deleted_t *deleted = (bus_child_deleted_t *)compat_method(dev, ID_bus_child_deleted, NULL);
	int error = detach_child(dev, child);

	if (error == 0)
		error = device_delete_children(child);
	if (error != 0)
		return (error);
	if (deleted != NULL)
		deleted(dev, child);
	compat_forget(child);
	forget_number(child);
	return ((device_delete_child)(dev, child));
}

int
compat_detach_children(device_t dev)
{
	device_t *children;
	int count, error;

	error = device_get_children(dev, &children, &count);
	for (int i = 0; error == 0 && i < count; i++)
		error = detach_child(dev, children[i]);
	free(children, M_TEMP);
	return (error);
}

int
device_delete_children(device_t dev)
{
	device_t *children;
	int count, error;

	error = device_get_children(dev, &children, &count);
	for (int i = 0; error == 0 && i < count; i++)
		error = device_delete_child(dev, children[i]);
	free(children, M_TEMP);
	return (error);
}

int
bus_map_resource(device_t dev, int type, struct resource *r, struct resource_map_request *request,
    struct resource_map *map)
{
	map->r_bustag = r->r_bustag;
	map->r_bushandle = r->r_bushandle + request->offset;
	map->r_size = request->length;
	map->r_vaddr = (void *)map->r_bushandle;
	return (0);
}

int
pci_find_next_cap(device_t dev, int capability, int start, int *result)
{
	int offset = pci_read_config(dev, start + PCICAP_NEXTPTR, 1);

	while (offset != 0) {
		if (pci_read_config(dev, offset + PCICAP_ID, 1) == capability) {
			*result = offset;
			return (0);
		}
		offset = pci_read_config(dev, offset + PCICAP_NEXTPTR, 1);
	}
	return (ENOENT);
}

int
kproc_kthread_add(void (*func)(void *), void *arg, struct proc **proc, struct thread **thread, int flags,
    int pages, const char *process, const char *format, ...)
{
	struct thread *td;
	char name[32];
	va_list ap;
	int error;

	va_start(ap, format);
	vsnprintf(name, sizeof(name), format, ap);
	va_end(ap);
	error = kthread_add(func, arg, NULL, &td, 0, 0, "%s %s", process, name);
	if (error != 0)
		return (error);
	if (thread != NULL)
		*thread = td;
	sched_add(td, SRQ_BORING);
	return (0);
}

void
sbuf_putbuf(struct sbuf *sb)
{
	printf("%s", sbuf_data(sb));
}

int
sbuf_printf_drain(void *arg, const char *data, int length)
{
	printf("%.*s", length, data);
	return (length);
}

static const char zeros[ZERO_REGION_SIZE];
const void *zero_region = zeros;

// Drivers give this as the address of data that has none.
static char unmapped[1];
char *unmapped_buf = unmapped;

// Drivers write out what their controllers have cached.
void
compat_shutdown(void)
{
	EVENTHANDLER_INVOKE(shutdown_post_sync, 0);
	EVENTHANDLER_INVOKE(shutdown_final, 0);
}

void
device_set_descf(device_t dev, const char *format, ...)
{
	char description[128];
	va_list ap;

	va_start(ap, format);
	vsnprintf(description, sizeof(description), format, ap);
	va_end(ap);
	device_set_desc_copy(dev, description);
}
