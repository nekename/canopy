/*
 * The HID devices of Bluetooth devices, which FreeBSD's drivers use like those on USB. Takes the place of pdbluetoothd's
 * own file, which uses I/O Kit.
 */
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <pthread.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include "pdbt.h"
#include "vhid.h"

#define MAX_DEVICES (MYNEWT_VAL(BLE_MAX_CONNECTIONS) * PDBT_HID_MAX_SERVICES)

/* Each has a thread that reads what the drivers send, and closes the device when the host writes to its pipe. */
struct device {
	int id, fd, pipe[2];
	bool numbered;
};

struct output {
	struct device *device;
	size_t size;
	uint8_t data[1 + VHID_MAX_REPORT]; /* the type first */
};

/* Only for the host's thread */
static struct device *devices[MAX_DEVICES];
static void (*output)(int, uint8_t, uint8_t, const uint8_t *, size_t, void *);

void
bthid_output_cb(void (*callback)(int, uint8_t, uint8_t, const uint8_t *, size_t, void *))
{
	output = callback;
}

/* The drivers do not wait for the result. */
void
bthid_output_done(void *context, int status)
{
}

static void
deliver(void *arg)
{
	struct output *o = arg;
	struct device *d = o->device;

	/* One that is gone is freed only after this. */
	if (devices[d->id] == d && o->size > 1)
		output(d->id, o->data[0] == 3 ? 2 : 1, d->numbered ? o->data[1] : 0, o->data + 1, o->size - 1, NULL);
	free(o);
}

static void
release(void *device)
{
	free(device);
}

static void *
read_output(void *arg)
{
	struct device *d = arg;
	struct pollfd files[] = { { .fd = d->fd, .events = POLLIN }, { .fd = d->pipe[0], .events = POLLIN } };

	while (poll(files, 2, -1) >= 0 && files[1].revents == 0) {
		struct output *o = malloc(sizeof(*o));
		ssize_t size = o == NULL ? -1 : read(d->fd, o->data, sizeof(o->data));

		if (size > 0) {
			o->device = d;
			o->size = (size_t)size;
			pdbt_post(deliver, o);
		} else
			free(o);
	}
	close(d->fd);
	close(d->pipe[0]);
	pdbt_post(release, d);
	return NULL;
}

int
bthid_create(const uint8_t *map, size_t size, uint16_t vendor, uint16_t product, uint16_t version, uint16_t source,
    uint32_t location, const char *name, const char *serial)
{
	struct vhid_create args = { .descriptor = (uintptr_t)map, .size = (uint16_t)size, .vendor = vendor,
	    .product = product, .version = version };
	struct device *d;
	pthread_t thread;
	int id, error;

	for (id = 0; id < MAX_DEVICES && devices[id] != NULL; id++)
		;
	if (id == MAX_DEVICES)
		return -ENOSPC;
	if ((d = calloc(1, sizeof(*d))) == NULL)
		return -ENOMEM;
	strlcpy(args.name, name, sizeof(args.name));
	strlcpy(args.serial, serial, sizeof(args.serial));
	d->id = id;
	d->numbered = hogp_map_uses_ids(map, size);
	if ((d->fd = open("/dev/vhid", O_RDWR | O_CLOEXEC)) == -1) {
		error = errno;
		free(d);
		return -error;
	}
	if (ioctl(d->fd, VHID_CREATE, &args) != 0 || pipe(d->pipe) != 0) {
		error = errno;
		close(d->fd);
		free(d);
		return -error;
	}
	if (pthread_create(&thread, NULL, read_output, d) != 0) {
		close(d->fd);
		close(d->pipe[0]);
		close(d->pipe[1]);
		free(d);
		return -EAGAIN;
	}
	pthread_detach(thread);
	devices[id] = d;
	return id;
}

int
bthid_input(int id, const uint8_t *report, size_t size)
{
	if (id < 0 || id >= MAX_DEVICES || devices[id] == NULL)
		return -ENXIO;
	return write(devices[id]->fd, report, size) == (ssize_t)size ? 0 : -EIO;
}

void
bthid_destroy(int id)
{
	if (id < 0 || id >= MAX_DEVICES || devices[id] == NULL)
		return;
	close(devices[id]->pipe[1]);
	devices[id] = NULL;
}
