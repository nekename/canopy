// Character devices. nodes.c gives some of them nodes that programs can open.
#pragma once

#include <sys/param.h>
#include <sys/kerneldump.h>

struct bio;
struct cdev;
struct knote;
struct thread;

typedef int d_open_t(struct cdev *dev, int flags, int type, struct thread *td);
typedef int d_close_t(struct cdev *dev, int flags, int type, struct thread *td);
typedef int d_ioctl_t(struct cdev *dev, u_long cmd, caddr_t data, int flags, struct thread *td);
typedef void d_strategy_t(struct bio *bp);
typedef int d_read_t(struct cdev *dev, struct uio *uio, int flags);
typedef d_read_t d_write_t;
typedef int d_poll_t(struct cdev *dev, int events, struct thread *td);
typedef void d_priv_dtor_t(void *data);
typedef int d_kqfilter_t(struct cdev *dev, struct knote *note);
struct vm_object;
typedef int d_mmap_single_t(struct cdev *dev, vm_ooffset_t *offset, vm_size_t size, struct vm_object **object, int prot);
typedef int dumper_t(void *arg, void *virtual, off_t offset, size_t length);

struct cdevsw {
	int d_version;
	u_int d_flags;
	const char *d_name;
	d_open_t *d_open;
	d_close_t *d_close;
	d_read_t *d_read;
	d_read_t *d_write;
	d_ioctl_t *d_ioctl;
	d_strategy_t *d_strategy;
	d_poll_t *d_poll;
	d_kqfilter_t *d_kqfilter;
	d_mmap_single_t *d_mmap_single;
};

struct cdev {
	u_int si_flags;
	void *si_drv1, *si_drv2;
	char si_name[32];
	struct cdevsw *si_devsw;
	int si_node; // or -1
	// Each open file has a copy of its device, with the driver's data for it and the threads that are using it.
	LIST_HEAD(, cdev) si_files;
	LIST_ENTRY(cdev) si_link;
	void *si_private;
	void (*si_destructor)(void *data);
	int si_users;
	bool si_gone;
	struct cdev *si_device; // that a file belongs to
};

// Drivers call these from functions that have the device or file in a variable of this name.
#define devfs_set_cdevpriv(data, destructor) (dev->si_private = (data), dev->si_destructor = (destructor), 0)
#define devfs_get_cdevpriv(data) (*(data) = dev->si_private, 0)
#define dev2udev(dev) node_number((dev)->si_node)
int node_number(int node);
bool nodes_open(void);

struct make_dev_args {
	int mda_flags, mda_unit, mda_uid, mda_gid, mda_mode;
	struct cdevsw *mda_devsw;
	void *mda_si_drv1, *mda_si_drv2;
};

#define D_VERSION 0
#define D_DISK 0x0002
#define D_TRACKCLOSE 0
#define SI_UNMAPPED 0x0400
#define UID_ROOT 0
#define GID_WHEEL 0
#define GID_OPERATOR 5
#define GID_ADMIN 80
#define GID_U2F GID_ADMIN
#define GID_GAMES 13
#define MAKEDEV_CHECKNAME 0
#define MAKEDEV_WAITOK 0
#define make_dev_alias_p(flags, dev, target, ...) ((void)(*(dev) = NULL), 0)
struct cdev *make_dev_alias(struct cdev *dev, const char *format, ...);
#define devtoname(dev) ((dev)->si_name)
#define physread NULL
#define physwrite NULL

#define make_dev_args_init(args) memset(args, 0, sizeof(*(args)))
struct cdev *make_dev(struct cdevsw *devsw, int unit, int uid, int gid, int mode, const char *format, ...);
int make_dev_s(struct make_dev_args *args, struct cdev **dev, const char *format, ...);
void destroy_dev(struct cdev *dev);
void delist_dev(struct cdev *dev);
