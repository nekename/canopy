// Where FreeBSD's drivers meet I/O Kit. Both sides include this, so it uses only basic types.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct disk;

struct storage_disk {
	struct disk *disk;
	void *controller;
	uint64_t size; // zero if there is no medium
	uint32_t block_size, physical_block_size, max_transfer;
	int read_only, removable;
	char product[180], serial[180];
};

enum storage_command { STORAGE_READ, STORAGE_WRITE, STORAGE_FLUSH };
typedef void storage_done(void *arg, int error);

// Called by the FreeBSD side. A null device means the controller being attached.
void *compat_controller(void *pci);
void *storage_disk_found(const struct storage_disk *info);
void storage_disk_changed(void *handle, const struct storage_disk *info);
void storage_disk_gone(void *handle);
// The interface is a struct ifnet. This gives the controller that presents it, which network_gone waits for.
void *network_found(void *interface, void *provider);
void network_gone(void *controller);
int compat_ps2_interrupt(int irq, void (*handler)(void *), void *arg);

// The PS/2 controller, while it is being attached
extern void *compat_ps2;

// Called by the I/O Kit side. The callback may run before storage_start returns.
void storage_start(struct disk *disk, enum storage_command command, uint64_t offset, void *data,
    uint32_t size, storage_done *done, void *arg);
void compat_time(long *seconds, long *nanoseconds);
void compat_shutdown(void);
int storage_eject(struct disk *disk);
void storage_disk_release(struct disk *disk);
void compat_ps2_attach(void);
void compat_run_with_giant(void (*handler)(void *), void *arg);

#ifdef __cplusplus
}
#endif
