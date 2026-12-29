// The parts of FreeBSD's kernel, other than disks, that storage drivers need and the compatibility layer
// leaves out.
#include <sys/param.h>
#include <sys/kthread.h>
#include <sys/rman.h>
#include <sys/sbuf.h>
#include <machine/stdarg.h>
#include <shared.h>
#include "storage.h"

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
storage_method(device_t dev, int id, kobjop_t otherwise)
{
	device_method_signature_t method = NULL;

	if (dev->driver != NULL)
		method = resolve_device_method(dev->driver, id);
	return (method != NULL ? (kobjop_t)method : otherwise);
}

int
storage_call(device_t dev, int id)
{
	int (*method)(device_t) = (int (*)(device_t))storage_method(dev, id, NULL);

	return (method != NULL ? method(dev) : ENXIO);
}

device_state_t
device_get_state(device_t dev)
{
	return (device_is_attached(dev) ? DS_ATTACHED : DS_NOTPRESENT);
}

int
device_probe(device_t dev)
{
	driver_t *driver = __haiku_select_miibus_driver(dev);

	if (driver == NULL || device_set_driver(dev, driver) != 0)
		return (ENXIO);
	strlcpy(dev->device_name, driver->name, sizeof(dev->device_name));
	snprintf(dev->nameunit, sizeof(dev->nameunit), "%s%d", driver->name, dev->unit);
	return (0);
}

// Recursive, unlike the layer's Giant, which it holds while a controller attaches.
struct mtx storage_topology;
// The device on a driver's own bus that is attaching. Attaching one can add and attach others.
static device_t storage_child;
MTX_SYSINIT(storage_topology, &storage_topology, "storage devices", MTX_RECURSE);

device_t
storage_attaching_child(void)
{
	return (mtx_owned(&storage_topology) ? storage_child : NULL);
}

int
device_probe_and_attach(device_t dev)
{
	device_t previous;
	int error;

	if (device_is_attached(dev))
		return (0);
	if (dev->driver == NULL && (error = device_probe(dev)) != 0)
		return (error);
	mtx_lock(&storage_topology);
	previous = storage_child;
	storage_child = dev;
	error = device_attach(dev);
	storage_child = previous;
	mtx_unlock(&storage_topology);
	return (error);
}

// The layer's version attaches devices again if they were attached already.
int
storage_attach_children(device_t dev)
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

	return (storage_method(dev, desc->id, NULL) != NULL ? &own : &desc->deflt);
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

void
getnanotime(struct timespec *ts)
{
	storage_time(&ts->tv_sec, &ts->tv_nsec);
}

// Drivers write out what their controllers have cached.
void
storage_shutdown(void)
{
	EVENTHANDLER_INVOKE(shutdown_post_sync, 0);
	EVENTHANDLER_INVOKE(shutdown_final, 0);
}
