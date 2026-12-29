// Resources of devices on a bus that a driver provides. kernel.c implements these.
#pragma once
#include_next <sys/rman.h>

typedef unsigned long rman_res_t;

struct rman {
	int rm_type;
	rman_res_t rm_start, rm_end;
	const char *rm_descr;
};

#define RMAN_ARRAY 2

int rman_init(struct rman *rm);
int rman_fini(struct rman *rm);
int rman_manage_region(struct rman *rm, rman_res_t start, rman_res_t end);
struct resource *rman_reserve_resource(struct rman *rm, rman_res_t start, rman_res_t end,
    rman_res_t count, u_int flags, device_t dev);
int rman_release_resource(struct resource *r);

#define rman_get_end(r) (rman_get_start(r) + rman_get_size(r) - 1)
#define rman_set_bushandle(r, handle) ((r)->r_bushandle = (handle))
#define rman_set_bustag(r, tag) ((r)->r_bustag = (tag))
