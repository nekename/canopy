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

// A HID device on an I2C bus, as ACPI describes it
struct i2c_device {
	struct i2c_device *next;
	void *service;
	char name[16], uid[16];
	uint32_t address, descriptor;
	uint16_t standard[3], fast[3]; // the controller's timings at 100 and 400 kHz, or zeros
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
// Calls the handler on a thread of its own for the first interrupt of a service. Null if it has none.
void *compat_interrupt(void *service, void (*handler)(void *), void *arg);
void compat_interrupt_stop(void *interrupt);
const char *compat_i2c_controller_name(void);
void *compat_i2c_registers(unsigned long *size);
const struct i2c_device *compat_i2c_devices(void); // on the controller that is being attached

// The PS/2 controller, while it is being attached
extern void *compat_ps2;
// The I2C controller, if it is not on PCI
extern void *compat_i2c_controller;

// Called by the I/O Kit side. The callback may run before storage_start returns.
void storage_start(struct disk *disk, enum storage_command command, uint64_t offset, void *data,
    uint32_t size, storage_done *done, void *arg);
void compat_time(long *seconds, long *nanoseconds);
void compat_shutdown(void);
int storage_eject(struct disk *disk);
void storage_disk_release(struct disk *disk);
void compat_ps2_attach(void);
void compat_i2c_attach(void);
void compat_run_with_giant(void (*handler)(void *), void *arg);

#ifdef __cplusplus
}
#endif
