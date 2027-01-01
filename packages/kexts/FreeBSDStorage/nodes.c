// Device nodes for input and sound devices. Other drivers' character devices exist only as objects for them to hold on to.
#include <sys/param.h>
#include <sys/conf.h>
#include <sys/fcntl.h>
#include <sys/poll.h>
#include <sys/selinfo.h>
#include <sys/uio.h>
#include "nodes.h"

static struct cdev *nodes[NODES];
static struct sx nodes_lock; // held while a device is opened, closed or destroyed
static struct mtx users_lock;
static int files_open;

static void
nodes_init(void *unused)
{
	sx_init(&nodes_lock, "device nodes");
	mtx_init(&users_lock, "device node users", NULL, MTX_DEF);
}
// Before the drivers, some of which create nodes when they start
SYSINIT(nodes, SI_SUB_LOCK, SI_ORDER_ANY, nodes_init, NULL);

static bool
is_input(struct cdev *dev)
{
	return (strncmp(dev->si_name, "input/", 6) == 0);
}

int
make_dev_s(struct make_dev_args *args, struct cdev **result, const char *format, ...)
{
	struct cdev *dev = malloc(sizeof(struct cdev), M_TEMP, M_WAITOK | M_ZERO);
	int free_node = -1;
	va_list ap;

	dev->si_devsw = args->mda_devsw;
	dev->si_drv1 = args->mda_si_drv1;
	dev->si_drv2 = args->mda_si_drv2;
	dev->si_node = -1;
	LIST_INIT(&dev->si_files);
	va_start(ap, format);
	vsnprintf(dev->si_name, sizeof(dev->si_name), format, ap);
	va_end(ap);

	if (is_input(dev) || strncmp(dev->si_name, "dsp", 3) == 0 || strncmp(dev->si_name, "mixer", 5) == 0 ||
	    strncmp(dev->si_name, "midi", 4) == 0 || strcmp(dev->si_name, "sndstat") == 0) {
		sx_xlock(&nodes_lock);
		for (int i = NODES - 1; i >= 0; i--) {
			if (nodes[i] == NULL)
				free_node = i;
			else if (strcmp(nodes[i]->si_name, dev->si_name) == 0) {
				sx_xunlock(&nodes_lock);
				free(dev, M_TEMP);
				return (EEXIST);
			}
		}
		if (free_node == -1) {
			sx_xunlock(&nodes_lock);
			free(dev, M_TEMP);
			return (ENOMEM);
		}
		dev->si_node = free_node;
		nodes[free_node] = dev;
		*result = dev;
		sx_xunlock(&nodes_lock);
		node_publish(free_node, dev->si_name, args->mda_uid, args->mda_gid, args->mda_mode);
	}
	*result = dev;
	return (0);
}

static void
close_file(struct cdev *file)
{
	if (file->si_destructor != NULL)
		file->si_destructor(file->si_private);
	if (is_input(file))
		atomic_add_int(&files_open, -1);
}

// Closes what programs have open, like FreeBSD's version. Their later calls fail.
void
destroy_dev(struct cdev *dev)
{
	struct cdev *file;

	if (dev->si_node != -1) {
		sx_xlock(&nodes_lock);
		nodes[dev->si_node] = NULL;
		while ((file = LIST_FIRST(&dev->si_files)) != NULL) {
			mtx_lock(&users_lock);
			file->si_gone = true;
			while (file->si_users != 0)
				msleep(file, &users_lock, 0, "devdrn", 0);
			mtx_unlock(&users_lock);
			LIST_REMOVE(file, si_link);
			close_file(file);
		}
		sx_xunlock(&nodes_lock);
		node_unpublish(dev->si_node);
	}
	free(dev, M_TEMP);
}

int
node_open(int node, int flags, struct cdev **result)
{
	struct cdev *dev, *file;
	struct thread td = { .td_proc = &(struct proc){} };
	int error;

	sx_xlock(&nodes_lock);
	if ((dev = nodes[node]) == NULL) {
		sx_xunlock(&nodes_lock);
		return (ENXIO);
	}
	dev->si_private = NULL;
	dev->si_destructor = NULL;
	error = dev->si_devsw->d_open == NULL ? 0 : dev->si_devsw->d_open(dev, flags | O_NONBLOCK, 0, &td);
	if (error == 0) {
		file = malloc(sizeof(*file), M_TEMP, M_WAITOK);
		*file = *dev; // with what d_open left in si_private and si_destructor
		file->si_users = 0;
		LIST_INSERT_HEAD(&dev->si_files, file, si_link);
		if (is_input(dev))
			atomic_add_int(&files_open, 1);
		*result = file;
	}
	sx_xunlock(&nodes_lock);
	return (error);
}

void
node_close(struct cdev *file)
{
	sx_xlock(&nodes_lock);
	if (!file->si_gone) {
		LIST_REMOVE(file, si_link);
		close_file(file);
	}
	sx_xunlock(&nodes_lock);
	free(file, M_TEMP);
}

static bool
enter(struct cdev *file)
{
	bool there;

	mtx_lock(&users_lock);
	if ((there = !file->si_gone))
		file->si_users++;
	mtx_unlock(&users_lock);
	return (there);
}

static int
leave(struct cdev *file, int result)
{
	mtx_lock(&users_lock);
	if (--file->si_users == 0)
		wakeup(file);
	mtx_unlock(&users_lock);
	return (result);
}

// Never waits for data. The other side does, as sleeps here cannot be interrupted.
int
node_transfer(struct cdev *file, void *xnu_uio, long size, int write)
{
	struct uio uio = { .uio_resid = size, .uio_rw = write ? UIO_WRITE : UIO_READ, .uio_xnu = xnu_uio };
	d_read_t *transfer;

	if (!enter(file))
		return (ENODEV);
	transfer = write ? file->si_devsw->d_write : file->si_devsw->d_read;
	return (leave(file, transfer == NULL ? ENODEV : transfer(file, &uio, O_NONBLOCK)));
}

int
uiomove(void *data, int size, struct uio *uio)
{
	int error = node_move(data, size, uio->uio_xnu);

	if (error == 0)
		uio->uio_resid -= size;
	return (error);
}

int
node_ioctl(struct cdev *file, unsigned long command, void *data, int flags)
{
	struct thread td = {};

	if (!enter(file))
		return (ENODEV);
	return (leave(file, file->si_devsw->d_ioctl == NULL ? ENOTTY :
	    file->si_devsw->d_ioctl(file, command, data, flags, &td)));
}

// A device that is gone is ready, so that programs find out.
int
node_poll(struct cdev *file, int number, int write)
{
	struct thread td = { .td_file = number };

	// Input devices always take output.
	if ((write && is_input(file)) || file->si_devsw->d_poll == NULL || !enter(file))
		return (1);
	return (leave(file, file->si_devsw->d_poll(file, write ? POLLOUT : POLLIN, &td) != 0));
}

void
selrecord(struct thread *td, struct selinfo *info)
{
	info->si_file = td->td_file;
}

void
selwakeup(struct selinfo *info)
{
	node_wakeup(info->si_file);
}

bool
nodes_open(void)
{
	return (files_open != 0);
}

// kqueue works through select.
void
knlist_init_mtx(struct knlist *list, struct mtx *lock)
{
}

void
knlist_destroy(struct knlist *list)
{
}

void
knlist_cleardel(struct knlist *list, struct thread *td, int locked, int kill)
{
}

void
knlist_add(struct knlist *list, struct knote *note, int locked)
{
}

void
knlist_remove(struct knlist *list, struct knote *note, int locked)
{
}

void
knote(struct knlist *list, long hint, int flags)
{
}

int
knote_triv_copy(struct knote *note, struct proc *proc)
{
	return (0);
}

// Readers of lists that change only while no one reads them
static int readers;

void
epoch_enter(void)
{
	atomic_add_int(&readers, 1);
}

void
epoch_exit(void)
{
	atomic_add_int(&readers, -1);
}

void
epoch_wait(void)
{
	while (atomic_load_acq_int(&readers) != 0)
		pause("epoch", 1);
}
