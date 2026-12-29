// Character devices exist only as objects for drivers to hold on to; nothing can open them.
#pragma once

#include <sys/param.h>
#include <sys/kerneldump.h>

struct bio;
struct cdev;
struct thread;

typedef int d_open_t(struct cdev *dev, int flags, int type, struct thread *td);
typedef int d_close_t(struct cdev *dev, int flags, int type, struct thread *td);
typedef int d_ioctl_t(struct cdev *dev, u_long cmd, caddr_t data, int flags, struct thread *td);
typedef void d_strategy_t(struct bio *bp);
typedef int d_read_t(struct cdev *dev, struct uio *uio, int flags);
typedef int d_poll_t(struct cdev *dev, int events, struct thread *td);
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
};

struct cdev {
	u_int si_flags;
	void *si_drv1, *si_drv2;
	char si_name[32];
};

struct make_dev_args {
	int mda_flags, mda_unit, mda_uid, mda_gid, mda_mode;
	struct cdevsw *mda_devsw;
	void *mda_si_drv1, *mda_si_drv2;
};

#define D_VERSION 0
#define D_DISK 0x0002
#define SI_UNMAPPED 0x0400
#define UID_ROOT 0
#define GID_WHEEL 0
#define GID_OPERATOR 5
#define MAKEDEV_CHECKNAME 0
#define MAKEDEV_WAITOK 0
#define make_dev_alias_p(flags, dev, target, ...) ((void)(*(dev) = NULL), 0)
#define make_dev_alias(target, ...) ((struct cdev *)NULL)
#define make_dev(switch, ...) ((void)(switch), (struct cdev *)NULL)
#define devtoname(dev) ((dev)->si_name)
#define physread NULL
#define physwrite NULL

#define make_dev_args_init(args) memset(args, 0, sizeof(*(args)))
int make_dev_s(struct make_dev_args *args, struct cdev **dev, const char *format, ...);
void destroy_dev(struct cdev *dev);
