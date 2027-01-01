// What the two sides of this extension call of each other. They cannot include each other's headers.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct wireless_request {
	int type, value;
	uint16_t length;
	void *data; // in the kernel
};

int wireless_request(void *controller, struct wireless_request *request, int set);
int wireless_get_media(void *controller, int *current, int *mask, int *status, int *active);
int wireless_set_media(void *controller, int media);

#ifdef __cplusplus
}
#endif
