// Where FreeBSD's character devices meet XNU's. Both sides include this, so it uses only basic types.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct cdev;

#define NODES 128 // the most device nodes
#define NODE_FILES 1024 // the most that programs can have open. The first is never used.

// Called by the XNU side. An open file has a struct cdev of its own.
int node_open(int node, int flags, struct cdev **file);
void node_close(struct cdev *file);
int node_transfer(struct cdev *file, void *uio, long size, int write);
int node_ioctl(struct cdev *file, unsigned long command, void *data, int flags);
int node_poll(struct cdev *file, int number, int write);

// Called by the FreeBSD side.
void node_publish(int node, const char *name, int uid, int gid, int mode);
void node_unpublish(int node);
int node_move(void *data, int size, void *uio);
void node_wakeup(int number);
int node_number(int node); // that stat returns
// Adds to what kern.evdev.input tells about a device, which the first pointer identifies. The first call, without data,
// names the device. Without a size, the data is a string.
void node_describe(const void *device, const char *name, const void *data, int size);
void node_forget(const void *device);
void node_type(char c);

#ifdef __cplusplus
}
#endif
