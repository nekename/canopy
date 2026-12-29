// Buffers over user memory, which only the pass-through commands use. Without character devices nothing can
// send those.
#pragma once

#include <sys/bio.h>

struct buf {
	caddr_t b_data;
	int b_iocmd;
};

#define pbuf_zone NULL
#define uma_zalloc(zone, flags) (&(struct buf){ 0 })
#define uma_zfree(zone, item) ((void)(item))
#define vmapbuf(bp, address, size, mapped) (-1)
#define vunmapbuf(bp) ((void)(bp))
#define PHOLD(p)
#define PRELE(p)
#define mtxpool_sleep NULL
#define mtx_pool_find(pool, address) (&Giant)
