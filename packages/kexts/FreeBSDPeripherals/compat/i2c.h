// Included before the I2C drivers: the parts of ACPICA that they use, which look up what PDACPIPlatform found.
#pragma once
#include "iokit.h"

#define DEV_ACPI

typedef const struct i2c_device *ACPI_HANDLE;
typedef int ACPI_STATUS;
typedef uint32_t UINT32;
#define AE_OK 0
#define AE_TYPE 8
#define ACPI_FAILURE(status) ((status) != AE_OK)
#define ACPI_TYPE_INTEGER 1
#define ACPI_TYPE_PACKAGE 4
#define ACPI_UUID_LENGTH 16
#define ACPI_ALLOCATE_BUFFER 0
#define ACPI_STATE_D0 0
#define ACPI_DEVICE_PRESENT(status) ((status) & 1)
typedef union acpi_object {
	uint32_t Type;
	struct {
		uint32_t Type;
		uint64_t Value;
	} Integer;
	struct {
		uint32_t Type, Count;
		union acpi_object *Elements;
	} Package;
} ACPI_OBJECT;
typedef struct {
	size_t Length;
	void *Pointer;
} ACPI_BUFFER;
#define ACPI_VALID_HID 1
#define ACPI_VALID_UID 2
typedef struct {
	int Valid;
	struct {
		const char *String;
	} HardwareId, UniqueId;
} ACPI_DEVICE_INFO;

#define acpi_disabled(driver) 0
#define acpi_set_powerstate(dev, state) // PDACPIPlatform turned them on
#define acpi_GetInteger(handle, method, value) ((void)(value), AE_TYPE) // only devices that are there are found
#define acpi_EvaluateDSMTyped(handle, guid, revision, function, argument, buffer, type) \
	((void)(guid), compat_acpi_descriptor(handle, buffer))
#define acpi_MatchHid(handle, id) (strcmp(id, "PNP0C50") == 0) // ELAN0000's descriptor was looked up as well
#define AcpiOsFree(data) free(data, M_TEMP)
ACPI_HANDLE acpi_get_handle(device_t dev);
ACPI_STATUS compat_acpi_descriptor(ACPI_HANDLE handle, ACPI_BUFFER *result);
ACPI_STATUS AcpiEvaluateObject(ACPI_HANDLE handle, const char *method, void *arguments, ACPI_BUFFER *result);
ACPI_STATUS AcpiGetObjectInfo(ACPI_HANDLE handle, ACPI_DEVICE_INFO **info);
int compat_acpi_id_probe(device_t dev, char **ids, char **match);
#define ACPI_ID_PROBE(bus, dev, ids, match) compat_acpi_id_probe(dev, ids, match)

// The transfers of a device take the lock again that it holds, so the owner has to be right.
#undef sx_init
#undef sx_xlock
#undef sx_xunlock
#undef sx_try_xlock
#undef sx_xlocked
#define sx_init(lock, name) do { rw_lock_init(&(lock)->l, name); (lock)->sx_lock = 0; } while (0)
#define sx_xlock(lock) do { rw_lock_write_lock(&(lock)->l); (lock)->sx_lock = find_thread(NULL); } while (0)
#define sx_try_xlock(lock) (rw_lock_try_write_lock(&(lock)->l) ? ((lock)->sx_lock = find_thread(NULL), 1) : 0)
#define sx_xunlock(lock) do { (lock)->sx_lock = 0; rw_lock_write_unlock(&(lock)->l); } while (0)
#define sx_xlocked(lock) ((lock)->sx_lock == (uintptr_t)find_thread(NULL))

struct resource_list {
	int unused;
};
#define ACPI_PNP_INFO(...)
#define ACPICOMPAT_PNP_INFO(...)
#define DS_ATTACHING 20
// Controllers have no resources for their buses.
static void no_resources(void) { }
#define bus_generic_activate_resource no_resources
#define bus_generic_adjust_resource no_resources
#define bus_generic_alloc_resource no_resources
#define bus_generic_deactivate_resource no_resources
#define bus_generic_release_resource no_resources
#define bus_generic_setup_intr no_resources
#define bus_generic_teardown_intr no_resources
#define PI_TTY PI_NET
#define __INT_MIN (-__INT_MAX__ - 1)
#undef errno // the name of an argument
#define C_PREL(precision) 0
#define taskqueue_enqueue_timeout_sbt(queue, task, sbt, precision, flags) \
	taskqueue_enqueue_timeout(queue, task, MAX(sbttoticks(sbt), 1))
