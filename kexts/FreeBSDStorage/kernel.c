// The parts of FreeBSD's kernel, other than disks, that storage drivers need and the compatibility layer
// leaves out.
#include <sys/param.h>
#include <sys/kthread.h>
#include <sys/rman.h>
#include <sys/sbuf.h>
#include <machine/stdarg.h>
#include <shared.h>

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
	return (0);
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
