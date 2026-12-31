// The display as the firmware set it up. Each side includes this, so it uses only basic types.
#pragma once

#include <sys/types.h>

struct screen {
	uint64_t address;
	unsigned int width, height, pitch;
};

#ifdef __cplusplus
extern "C"
#endif
int firmware_screen(void *pci, struct screen *screen); // Fails if it is not in the memory of this card
int linux_screen_attach(void *device, const struct screen *screen);
