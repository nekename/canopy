// Zones are plain allocations.
#pragma once

typedef struct uma_zone {
	size_t size;
} *uma_zone_t;

#define UMA_ALIGN_PTR 0

static inline uma_zone_t
uma_zcreate(const char *name, size_t size, void *ctor, void *dtor, void *init, void *fini, int align,
    int flags)
{
	uma_zone_t zone = malloc(sizeof(*zone), M_TEMP, M_WAITOK);

	zone->size = size;
	return (zone);
}
#define uma_zalloc(zone, flags) malloc((zone)->size, M_TEMP, flags)
#define uma_zfree(zone, item) free(item, M_TEMP)
#define uma_zdestroy(zone) free(zone, M_TEMP)
