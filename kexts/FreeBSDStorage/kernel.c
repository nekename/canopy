// The parts of FreeBSD's kernel, other than disks, that storage drivers need and the compatibility layer
// leaves out.
#include <sys/param.h>
#include <sys/kthread.h>
#include <sys/rman.h>
#include <sys/sbuf.h>
#include <machine/stdarg.h>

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
