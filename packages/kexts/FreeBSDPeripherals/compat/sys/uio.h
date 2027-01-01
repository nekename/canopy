// FreeBSD's struct uio, which the layer leaves out.
#pragma once
#include_next <sys/uio.h>

enum uio_rw { UIO_READ, UIO_WRITE };
enum uio_seg { UIO_USERSPACE, UIO_SYSSPACE };

struct uio {
	struct iovec *uio_iov;
	int uio_iovcnt;
	off_t uio_offset;
	ssize_t uio_resid;
	enum uio_seg uio_segflg;
	enum uio_rw uio_rw;
	struct thread *uio_td;
	void *uio_xnu;
};

#define uiomove node_uiomove // XNU has a function of the same name
int uiomove(void *data, int size, struct uio *uio);
