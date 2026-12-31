// Resources of devices on a bus that a driver provides. kernel.c implements these.
#pragma once
#include_next <sys/rman.h>
#include <vm/vm.h>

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

#define rman_get_virtual(r) ((void *)rman_get_bushandle(r))
// The layer's version returns the address that registers are mapped at.
#define rman_get_start(r) \
	((r)->r_type == SYS_RES_MEMORY ? pmap_kextract((r)->r_bushandle) : (r)->r_bushandle)
#define rman_get_end(r) (rman_get_start(r) + rman_get_size(r) - 1)
#define rman_set_bushandle(r, handle) ((r)->r_bushandle = (handle))
#define rman_set_bustag(r, tag) ((r)->r_bustag = (tag))

// Registers are mapped when they are allocated.
struct resource_map {
	bus_space_tag_t r_bustag;
	bus_space_handle_t r_bushandle;
	bus_size_t r_size;
	void *r_vaddr;
};

struct resource_map_request {
	size_t size;
	rman_res_t offset, length;
};

#define RF_UNMAPPED 0
#define resource_init_map_request(request) memset(request, 0, sizeof(*(request)))
int bus_map_resource(device_t dev, int type, struct resource *r, struct resource_map_request *request,
    struct resource_map *map);
#define bus_unmap_resource(dev, type, r, map) 0
