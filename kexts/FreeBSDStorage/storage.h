// Where FreeBSD's disks meet I/O Kit's. Both sides include this, so it uses only basic types.
#pragma once

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct disk;

struct storage_disk {
	struct disk *disk;
	void *pci; // the controller's IOPCIDevice, or null if it is the one being attached
	uint64_t size;
	uint32_t block_size, physical_block_size, max_transfer;
	int read_only;
	char product[180], serial[180];
};

enum storage_command { STORAGE_READ, STORAGE_WRITE, STORAGE_FLUSH };
typedef void storage_done(void *arg, int error);

// Called by the FreeBSD side. The handle goes back in storage_disk_gone.
void *storage_disk_found(const struct storage_disk *info);
void storage_disk_gone(void *handle);

// Called by the I/O Kit side. The callback may run before storage_start returns.
void storage_start(struct disk *disk, enum storage_command command, uint64_t offset, void *data,
    uint32_t size, storage_done *done, void *arg);
void storage_disk_release(struct disk *disk);

#ifdef __cplusplus
}
#endif
