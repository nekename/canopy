// Gives programs FreeBSD's input, sound and USB devices as nodes in /dev. XNU tells a driver only which device number a call
// is for, so each open file gets a number of its own, as in PureDarwin's PDDRMDri. Programs only see that of the node.
#include <IOKit/IOLib.h>
#include <kern/thread_call.h>
#include <miscfs/devfs/devfs.h>
#include <sys/conf.h>
#include <sys/fcntl.h>
#include <sys/proc.h>
#include <sys/select.h>
#include <sys/sysctl.h>
#include <sys/uio.h>
#include <sys/kauth.h>
#include <sys/vnode.h>

#include "nodes.h"

// Only the kernel itself gets these from <sys/conf.h>.
#ifndef CDEVSW_SELECT_KQUEUE
#define CDEVSW_SELECT_KQUEUE 0x01
extern "C" int cdevsw_setkqueueok(int major, const struct cdevsw *devsw, int flags);
#endif
// Only the kernel itself gets it from <sys/errno.h>.
#ifndef EREDRIVEOPEN
#define EREDRIVEOPEN (-6)
#endif
extern "C" int devfs_is_ready(void);
extern "C" void *get_bsdthread_info(thread_t thread);
extern "C" void uthread_set_returnval(void *thread, int value);
extern "C" void cons_cinput(char c);
extern "C" void devctl_notify(const char *system, const char *subsystem, const char *type, const char *data);

#define NUMBER(node, file) ((file) * NODES + (node))
#define NODE(number) (minor(number) % NODES)
#define FILE_NUMBER(number) (minor(number) / NODES)
#define FILE(number) (files[FILE_NUMBER(number)])

static struct {
	bool used;
	struct cdev *file;
	struct selinfo waiting;
	volatile uint32_t wakeups;
} files[NODE_FILES];

static struct {
	char name[32], alias[32];
	int uid, gid, mode;
	bool wanted;
	void *handle, *alias_handle;
} nodes[NODES];

static int device_major;
static lck_mtx_t *files_lock; // devfs calls clone with its own lock held
static lck_mtx_t *nodes_lock;
static thread_call_t publisher;

// Chooses the number that opening the node would use. Looking the node up also asks for one, and nothing says when that
// is no longer needed, so only opening takes it.
static int clone(dev_t dev, int action)
{
	int number = 1;

	if (action != DEVFS_CLONE_ALLOC)
		return -1;
	lck_mtx_lock(files_lock);
	while (number < NODE_FILES && files[number].used)
		number++;
	lck_mtx_unlock(files_lock);
	return NUMBER(NODE(dev), number < NODE_FILES ? number : 0);
}

static int open(dev_t dev, int flags, int, proc_t)
{
	bool used;
	int error;

	if (FILE_NUMBER(dev) == 0)
		return ENFILE;
	lck_mtx_lock(files_lock);
	used = FILE(dev).used;
	FILE(dev).used = true;
	lck_mtx_unlock(files_lock);
	if (used)
		return EREDRIVEOPEN; // another program was faster, so look the node up again
	error = node_open(NODE(dev), flags, &FILE(dev).file);
	if (error)
		FILE(dev).used = false;
	return error;
}

static int close(dev_t dev, int, int, proc_t)
{
	node_close(FILE(dev).file);
	FILE(dev).file = nullptr;
	selthreadclear(&FILE(dev).waiting);
	FILE(dev).used = false;
	return 0;
}

static int transfer(dev_t dev, uio_t uio, int flags, int write)
{
	int number = FILE_NUMBER(dev);

	for (;;) {
		uint32_t wakeups = FILE(dev).wakeups;
		int error = node_transfer(FILE(dev).file, uio, uio_resid(uio), write);

		if (error != EWOULDBLOCK || (flags & IO_NDELAY))
			return error;
		if (node_poll(FILE(dev).file, number, write))
			continue;
		lck_mtx_lock(files_lock);
		error = 0;
		while (!error && FILE(dev).wakeups == wakeups)
			error = msleep(&FILE(dev), files_lock, PCATCH, "devnode", nullptr);
		lck_mtx_unlock(files_lock);
		if (error)
			return error;
	}
}

static int read(dev_t dev, uio_t uio, int flags)
{
	return transfer(dev, uio, flags, 0);
}

static int write(dev_t dev, uio_t uio, int flags)
{
	return transfer(dev, uio, flags, 1);
}

static int ioctl(dev_t dev, u_long command, caddr_t data, int flags, proc_t)
{
	int result = 0, error = node_ioctl(FILE(dev).file, command, data, flags, &result);

	// XNU has no other way for drivers to return anything but an error.
	if (!error && result)
		uthread_set_returnval(get_bsdthread_info(current_thread()), result);
	return error;
}

static int select(dev_t dev, int which, void *link, proc_t proc)
{
	// Anything that arrives after this wakes the program.
	selrecord(proc, &FILE(dev).waiting, link);
	return node_poll(FILE(dev).file, FILE_NUMBER(dev), which == FWRITE);
}

static const struct cdevsw devsw = {
	.d_open = open,
	.d_close = close,
	.d_read = read,
	.d_write = write,
	.d_ioctl = ioctl,
	.d_stop = eno_stop,
	.d_reset = eno_reset,
	.d_select = select,
	.d_mmap = eno_mmap,
	.d_strategy = eno_strat,
	.d_reserved_1 = eno_getc,
	.d_reserved_2 = eno_putc,
};

void node_wakeup(int number)
{
	lck_mtx_lock(files_lock);
	files[number].wakeups++;
	wakeup(&files[number]);
	lck_mtx_unlock(files_lock);
	selwakeup(&files[number].waiting);
}

int node_move(void *data, int size, void *uio)
{
	return uiomove((const char *)data, size, (uio_t)uio);
}

// Types on the console, which is there once the root filesystem is.
void node_type(char c)
{
	static bool ready;

	if (!ready) {
		vnode_t root = vfs_rootvnode();

		if (!root)
			return;
		vnode_put(root);
		ready = true;
	}
	cons_cinput(c);
}

static void announce(const char *type, const char *name)
{
	char data[48];

	snprintf(data, sizeof(data), "cdev=%s", name);
	devctl_notify("DEVFS", "CDEV", type, data);
}

static void *make_node(int node, const char *name)
{
	return devfs_make_node_clone(makedev(device_major, node), DEVFS_CHAR, nodes[node].uid, nodes[node].gid,
	    nodes[node].mode, clone, "%s", name);
}

// Keyboards are found before /dev is there.
static void publish(thread_call_param_t, thread_call_param_t)
{
	uint64_t deadline;

	if (!devfs_is_ready()) {
		clock_interval_to_deadline(100, kMillisecondScale, &deadline);
		thread_call_enter_delayed(publisher, deadline);
		return;
	}
	lck_mtx_lock(nodes_lock);
	for (int i = 0; i < NODES; i++) {
		if (!nodes[i].wanted)
			continue;
		nodes[i].wanted = false;
		nodes[i].handle = make_node(i, nodes[i].name);
		if (nodes[i].alias[0])
			nodes[i].alias_handle = make_node(i, nodes[i].alias);
		announce("CREATE", nodes[i].name);
	}
	lck_mtx_unlock(nodes_lock);
}

void node_publish(int node, const char *name, int uid, int gid, int mode)
{
	lck_mtx_lock(nodes_lock);
	strlcpy(nodes[node].name, name, sizeof(nodes[node].name));
	nodes[node].uid = uid;
	nodes[node].gid = gid;
	nodes[node].mode = mode;
	nodes[node].alias[0] = '\0';
	nodes[node].wanted = true;
	lck_mtx_unlock(nodes_lock);
	publish(nullptr, nullptr);
}

void node_alias(int node, const char *name)
{
	lck_mtx_lock(nodes_lock);
	if (nodes[node].handle)
		nodes[node].alias_handle = make_node(node, name);
	else
		strlcpy(nodes[node].alias, name, sizeof(nodes[node].alias));
	lck_mtx_unlock(nodes_lock);
}

void node_unpublish(int node)
{
	lck_mtx_lock(nodes_lock);
	void *handle = nodes[node].handle, *alias = nodes[node].alias_handle;
	char name[sizeof(nodes[node].name)];
	strlcpy(name, nodes[node].name, sizeof(name));
	nodes[node].handle = nodes[node].alias_handle = nullptr;
	nodes[node].wanted = false;
	lck_mtx_unlock(nodes_lock);
	if (alias)
		devfs_remove(alias);
	if (handle) {
		devfs_remove(handle);
		announce("DESTROY", name);
	}
}

int node_copy_string(const void *from, void *to, unsigned long size)
{
	size_t length;

	return copyinstr((user_addr_t)from, to, size, &length);
}

int node_privileged(void)
{
	return kauth_cred_issuser(kauth_cred_get());
}

int node_number(int node)
{
	return node < 0 ? NODEV : makedev(device_major, node);
}

SYSCTL_DECL(_kern);
SYSCTL_NODE(_kern, OID_AUTO, evdev, CTLFLAG_RD | CTLFLAG_LOCKED, 0, "Input devices");
SYSCTL_NODE(_kern_evdev, OID_AUTO, input, CTLFLAG_RD | CTLFLAG_LOCKED, 0, "Input devices by number");
SYSCTL_NODE(, OID_AUTO, dev, CTLFLAG_RD | CTLFLAG_LOCKED, 0, "Devices by driver and number");

const char node_inputs = 0, node_devices = 0;

static struct fact {
	const void *device;
	char name[16];
	struct sysctl_oid oid;
	struct sysctl_oid_list facts;
	struct fact *next;
} *facts; // the newest first, and changed with nodes_lock held

static struct sysctl_oid_list *facts_of(const void *device)
{
	if (device == &node_inputs)
		return &sysctl__kern_evdev_input_children;
	if (device == &node_devices)
		return &sysctl__dev_children;
	for (struct fact *fact = facts; fact; fact = fact->next) {
		if (fact->device == device && fact->oid.oid_arg1 == &fact->facts)
			return &fact->facts;
	}
	return nullptr;
}

static void add_fact(const void *device, const void *parent, const char *name, void *data, int type, int size)
{
	struct fact *fact = IOMallocType(struct fact);

	fact->device = device;
	strlcpy(fact->name, name, sizeof(fact->name));
	fact->oid.oid_parent = facts_of(parent);
	fact->oid.oid_number = OID_AUTO;
	fact->oid.oid_kind = CTLFLAG_RD | CTLFLAG_LOCKED | CTLFLAG_OID2 | type;
	fact->oid.oid_arg1 = type == CTLTYPE_NODE ? &fact->facts : data;
	fact->oid.oid_arg2 = size;
	fact->oid.oid_name = fact->name;
	fact->oid.oid_handler = type == CTLTYPE_NODE ? nullptr :
	    type == CTLTYPE_STRING ? sysctl_handle_string : sysctl_handle_opaque;
	fact->oid.oid_fmt = type == CTLTYPE_NODE ? "N" : type == CTLTYPE_STRING ? "A" : "S";
	fact->oid.oid_descr = "";
	fact->oid.oid_version = SYSCTL_OID_VERSION;
	fact->next = facts;
	facts = fact;
	sysctl_register_oid(&fact->oid);
}

void node_introduce(const void *device, const void *parent, const char *name)
{
	lck_mtx_lock(nodes_lock);
	if (!facts_of(device))
		add_fact(device, parent, name, nullptr, CTLTYPE_NODE, 0);
	lck_mtx_unlock(nodes_lock);
}

void node_describe(const void *device, const char *name, const void *data, int size)
{
	lck_mtx_lock(nodes_lock);
	if (size) {
		add_fact(device, device, name, (void *)data, CTLTYPE_OPAQUE, size);
	} else {
		size_t length = strlen((const char *)data) + 1;
		void *copy = IOMallocData(length);

		memcpy(copy, data, length);
		add_fact(device, device, name, copy, CTLTYPE_STRING, 0);
	}
	lck_mtx_unlock(nodes_lock);
}

void node_forget(const void *device)
{
	lck_mtx_lock(nodes_lock);
	for (struct fact **link = &facts, *fact; (fact = *link);) {
		if (fact->device != device) {
			link = &fact->next;
			continue;
		}
		*link = fact->next;
		sysctl_unregister_oid(&fact->oid);
		if (fact->oid.oid_handler == sysctl_handle_string)
			IOFreeData(fact->oid.oid_arg1, strlen((const char *)fact->oid.oid_arg1) + 1);
		IOFreeType(fact, struct fact);
	}
	lck_mtx_unlock(nodes_lock);
}

// Runs before I/O Kit starts any driver.
__attribute__((constructor)) static void start()
{
	lck_grp_t *group = lck_grp_alloc_init("device nodes", LCK_GRP_ATTR_NULL);

	files_lock = lck_mtx_alloc_init(group, LCK_ATTR_NULL);
	nodes_lock = lck_mtx_alloc_init(group, LCK_ATTR_NULL);
	publisher = thread_call_allocate(publish, nullptr);
	device_major = cdevsw_add(-1, &devsw);
	cdevsw_setkqueueok(device_major, &devsw, CDEVSW_SELECT_KQUEUE);
	sysctl_register_oid(&sysctl__kern_evdev);
	sysctl_register_oid(&sysctl__kern_evdev_input);
	sysctl_register_oid(&sysctl__dev);
}
