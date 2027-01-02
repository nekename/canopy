// The parts of OpenBSD's kernel interface that its GPIO drivers use. OpenBSDGPIO.cpp has the functions.
#pragma once

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

struct device {
	char dv_xname[16];
};
struct cfdriver {
	void *cd_devs;
	const char *cd_name;
	int cd_class;
};
struct cfdata {
	struct cfdriver *cf_driver;
};
struct cfattach {
	size_t ca_devsize;
	int (*ca_match)(struct device *parent, void *match, void *aux);
	void (*ca_attach)(struct device *parent, struct device *self, void *aux);
	int (*ca_detach)(struct device *self, int flags);
	int (*ca_activate)(struct device *self, int act);
};

struct acpi_softc;
struct acpi_gpio {
	void *cookie;
	int (*read_pin)(void *cookie, int pin);
	void (*write_pin)(void *cookie, int pin, int value);
	void (*intr_establish)(void *cookie, int pin, int flags, int level, int (*func)(void *), void *arg);
	void (*intr_enable)(void *cookie, int pin);
	void (*intr_disable)(void *cookie, int pin);
};
struct aml_node {
	const char *name;
	struct acpi_gpio *gpio;
	void *handle;
};

typedef int bus_space_tag_t;
typedef uintptr_t bus_space_handle_t;
typedef size_t bus_size_t;
struct acpi_attach_args {
	struct aml_node *aaa_node;
	const char *aaa_dev;
	uint64_t aaa_addr[8], aaa_size[8];
	bus_space_tag_t aaa_bst[8];
	int aaa_naddr;
	uint32_t aaa_irq[8], aaa_irq_flags[8];
	int aaa_nirq;
};

int acpi_matchhids(struct acpi_attach_args *aaa, const char *hids[], const char *driver);
void *acpi_intr_establish(int irq, int flags, int level, int (*handler)(void *), void *arg, const char *name);
int aml_evalinteger(struct acpi_softc *sc, struct aml_node *node, const char *name, int count, void *args, int64_t *value);
int bus_space_map(bus_space_tag_t tag, uint64_t address, bus_size_t size, int flags, bus_space_handle_t *handle);
void *openbsd_alloc(size_t size);
void openbsd_free(void *data, size_t size);

#define bus_space_unmap(tag, handle, size)
#define bus_space_read_4(tag, handle, offset) (*(volatile uint32_t *)((handle) + (offset)))
#define bus_space_write_4(tag, handle, offset, value) (*(volatile uint32_t *)((handle) + (offset)) = (value))
#define acpi_register_gpio(sc, node)
#define aml_register_regionspace(node, space, cookie, handler) ((void)(handler))
#define intr_set_wakeup(cookie)

// In interrupts() of a resource, 1 means edges. The others only need to differ.
#define LR_GPIO_MODE 0x1
#define LR_GPIO_LEVEL 0x0
#define LR_GPIO_EDGE 0x1
#define LR_GPIO_POLARITY 0x6
#define LR_GPIO_ACTHI 0x0
#define LR_GPIO_ACTLO 0x2
#define LR_GPIO_ACTBOTH 0x4

#define ACPI_IOREAD 0
#define DVACT_SUSPEND 1
#define DVACT_RESUME 2
#define DV_DULL 0
#define IPL_BIO 0
#define IPL_WAKEUP 0x100
#define splraise(level) (level)
#define splx(level) ((void)(level))
#define EINVAL 22
#define nitems(array) (sizeof(array) / sizeof((array)[0]))

#ifndef __cplusplus
void panic(const char *format, ...) __attribute__((__format__(__printf__, 1, 2)));
#define M_DEVBUF 0
#define M_WAITOK 0
#define M_ZERO 0
#define mallocarray(count, size, type, flags) openbsd_alloc((size_t)(count) * (size))
#define free(data, type, size) openbsd_free(data, size)
#define strcmp __builtin_strcmp
#define printf(...) ((void)0)
#define KASSERT(condition) ((condition) ? (void)0 : panic("%s: %s", __func__, #condition))
#endif

#ifdef __cplusplus
}
#endif
