// Attaches OpenBSD's GPIO drivers to the controllers whose pins carry the interrupts of devices, when the first of them
// is asked for. Other controllers are left as the firmware set them up.
#include <IOKit/IODeviceMemory.h>
#include <IOKit/IOLib.h>

extern "C" {
#include <uacpi/uacpi.h>
#include <uacpi/utilities.h>
}

#include "PDACPIGPIO.h"
#include "PDACPIPlatformExpert.h"
#include "openbsd.h"

extern "C" {
extern const struct cfattach aplgpio_ca, bytgpio_ca, chvgpio_ca, glkgpio_ca, pchgpio_ca;
extern struct cfdriver aplgpio_cd, bytgpio_cd, chvgpio_cd, glkgpio_cd, pchgpio_cd;
const void *pchgpio_find_group(void *sc, int pin);
}

static const struct {
	const struct cfattach *attach;
	struct cfdriver *driver;
} drivers[] = {
	{ &aplgpio_ca, &aplgpio_cd },
	{ &bytgpio_ca, &bytgpio_cd },
	{ &chvgpio_ca, &chvgpio_cd },
	{ &glkgpio_ca, &glkgpio_cd },
	{ &pchgpio_ca, &pchgpio_cd },
};

struct Pin {
	struct Controller *controller;
	int number;
	bool level, fired;
	void (*handler)(void *);
	void *arg;
};

// Atoms have up to four controllers, and few devices have more than a touchpad and a touchscreen.
struct Controller {
	struct aml_node node;
	const struct cfattach *attach;
	IOSimpleLock *lock;
	IOService *nub;
	int (*interrupt)(void *);
	void *arg;
	struct Pin pins[8];
	unsigned count;
};
static struct Controller controllers[8];
static IOLock *claiming = IOLockAlloc();
static struct Controller *attaching;

int acpi_matchhids(struct acpi_attach_args *aaa, const char *hids[], const char *)
{
	return uacpi_device_matches_pnp_id((uacpi_namespace_node *)aaa->aaa_node->handle, hids);
}

int aml_evalinteger(struct acpi_softc *, struct aml_node *node, const char *name, int, void *, int64_t *value)
{
	uacpi_u64 result = 0;
	uacpi_id_string *id;

	if (uacpi_eval_simple_integer((uacpi_namespace_node *)node->handle, name, &result) != UACPI_STATUS_OK) {
		if (uacpi_eval_uid((uacpi_namespace_node *)node->handle, &id) != UACPI_STATUS_OK)
			return -1;
		result = strtoul(id->value, nullptr, 10);
		uacpi_free_id_string(id);
	}
	*value = (int64_t)result;
	return 0;
}

int bus_space_map(bus_space_tag_t, uint64_t address, bus_size_t size, int, bus_space_handle_t *handle)
{
	IODeviceMemory *memory = IODeviceMemory::withRange(address, size);
	IOMemoryMap *map = memory ? memory->map(kIOMapInhibitCache) : nullptr;

	OSSafeReleaseNULL(memory);
	if (!map)
		return -1;
	*handle = map->getVirtualAddress(); // for good, as the controllers stay
	return 0;
}

void *openbsd_alloc(size_t size)
{
	return IOMallocZeroData(size);
}

void openbsd_free(void *data, size_t size)
{
	if (data)
		IOFreeData(data, size);
}

// The drivers expect that nothing else runs meanwhile. Devices hear of their interrupts after that, as they turn off
// the pin themselves too.
static void interrupt(OSObject *, void *arg, IOService *, int)
{
	struct Controller *controller = (struct Controller *)arg;

	IOSimpleLockLock(controller->lock);
	controller->interrupt(controller->arg);
	IOSimpleLockUnlock(controller->lock);
	for (unsigned i = 0; i < controller->count; i++) {
		struct Pin *pin = &controller->pins[i];

		if (pin->fired) {
			pin->fired = false;
			pin->handler(pin->arg);
		}
	}
}

static int pin_interrupt(void *arg)
{
	struct Pin *pin = (struct Pin *)arg;

	if (pin->level)
		pin->controller->node.gpio->intr_disable(pin->controller->node.gpio->cookie, pin->number);
	pin->fired = true;
	return 1;
}

void *acpi_intr_establish(int irq, int flags, int, int (*handler)(void *), void *arg, const char *)
{
	PDACPIPlatformExpert *expert = OSDynamicCast(PDACPIPlatformExpert, IOService::getPlatform());
	IOService *nub = OSTypeAlloc(IOService);

	if (!expert || !nub || !nub->init()) {
		OSSafeReleaseNULL(nub);
		return nullptr;
	}
	nub->setName("acpi-gpio");
	expert->setNubInterruptVector(nub, irq, flags);
	nub->attach(expert);
	attaching->interrupt = handler;
	attaching->arg = arg;
	if (nub->registerInterrupt(0, expert, interrupt, attaching) != kIOReturnSuccess) {
		nub->detach(expert);
		OSSafeReleaseNULL(nub);
		return nullptr;
	}
	attaching->nub = nub;
	return nub;
}

static uacpi_iteration_decision add_resource(void *arg, uacpi_resource *resource)
{
	// AppleAPIC's specifier flags (PICShared.h)
	enum { Level = 0x01, ActiveLow = 0x02, Shareable = 0x04 };
	struct acpi_attach_args *aaa = (struct acpi_attach_args *)arg;
	uint64_t address, size;

	switch (resource->type) {
	case UACPI_RESOURCE_TYPE_FIXED_MEMORY32:
		address = resource->fixed_memory32.address;
		size = resource->fixed_memory32.length;
		break;
	case UACPI_RESOURCE_TYPE_MEMORY32:
		address = resource->memory32.minimum;
		size = resource->memory32.length;
		break;
	case UACPI_RESOURCE_TYPE_ADDRESS32:
		address = resource->address32.minimum;
		size = resource->address32.address_length;
		break;
	case UACPI_RESOURCE_TYPE_ADDRESS64:
		address = resource->address64.minimum;
		size = resource->address64.address_length;
		break;
	case UACPI_RESOURCE_TYPE_EXTENDED_IRQ:
		if (aaa->aaa_nirq < 8 && resource->extended_irq.num_irqs) {
			aaa->aaa_irq[aaa->aaa_nirq] = resource->extended_irq.irqs[0];
			aaa->aaa_irq_flags[aaa->aaa_nirq++] = Shareable |
			    (resource->extended_irq.triggering == UACPI_TRIGGERING_LEVEL ? Level : 0) |
			    (resource->extended_irq.polarity == UACPI_POLARITY_ACTIVE_LOW ? ActiveLow : 0);
		}
		return UACPI_ITERATION_DECISION_CONTINUE;
	default:
		return UACPI_ITERATION_DECISION_CONTINUE;
	}
	if (aaa->aaa_naddr < 5) { // as many as pchgpio has room for
		aaa->aaa_addr[aaa->aaa_naddr] = address;
		aaa->aaa_size[aaa->aaa_naddr++] = size;
	}
	return UACPI_ITERATION_DECISION_CONTINUE;
}

static struct Controller *find(uacpi_namespace_node *node)
{
	for (struct Controller &controller : controllers) {
		if (controller.node.handle == node)
			return &controller;
	}
	return nullptr;
}

static struct Controller *attach(uacpi_namespace_node *node)
{
	struct Controller *controller = find(nullptr);
	struct acpi_attach_args aaa = {};
	uacpi_id_string *id;

	if (!controller || uacpi_eval_hid(node, &id) != UACPI_STATUS_OK)
		return nullptr;
	controller->node.handle = node;
	controller->node.name = "gpio";
	controller->lock = IOSimpleLockAlloc();
	aaa.aaa_node = &controller->node;
	aaa.aaa_dev = id->value;
	uacpi_for_each_device_resource(node, "_CRS", add_resource, &aaa);

	attaching = controller;
	for (auto &candidate : drivers) {
		struct cfdata match = { candidate.driver };

		if (candidate.attach->ca_match(nullptr, &match, &aaa)) {
			struct device *device = (struct device *)openbsd_alloc(candidate.attach->ca_devsize);

			controller->attach = candidate.attach;
			candidate.attach->ca_attach(nullptr, device, &aaa);
			break;
		}
	}
	if (controller->node.gpio)
		controller->nub->enableInterrupt(0);
	else
		IOLog("PDACPIPlatform: no driver for the GPIO controller %s\n", id->value);
	uacpi_free_id_string(id);
	return controller;
}

bool pd_gpio_claim_openbsd(const PDGPIOConnection *connection, void (*handler)(void *), void *arg)
{
	struct Controller *controller;
	struct acpi_gpio *gpio;
	struct Pin *pin;
	bool claimed = false;

	IOLockLock(claiming);
	controller = find(connection->controller);
	if (!controller)
		controller = attach(connection->controller);
	gpio = controller ? controller->node.gpio : nullptr;
	// Not all pins are known.
	if (gpio && controller->count < nitems(controller->pins) &&
	    (controller->attach != &pchgpio_ca || pchgpio_find_group(gpio->cookie, connection->pin))) {
		pin = &controller->pins[controller->count];
		*pin = { controller, connection->pin, connection->level, false, handler, arg };

		IOInterruptState state = IOSimpleLockLockDisableInterrupt(controller->lock);
		controller->count++;
		gpio->intr_establish(gpio->cookie, pin->number, (connection->level ? LR_GPIO_LEVEL : LR_GPIO_EDGE) |
		    (connection->polarity == UACPI_POLARITY_ACTIVE_LOW ? LR_GPIO_ACTLO :
		    connection->polarity == UACPI_POLARITY_ACTIVE_BOTH ? LR_GPIO_ACTBOTH : LR_GPIO_ACTHI), 0,
		    pin_interrupt, pin);
		gpio->intr_disable(gpio->cookie, pin->number);
		IOSimpleLockUnlockEnableInterrupt(controller->lock, state);
		claimed = true;
	}
	IOLockUnlock(claiming);
	return claimed;
}

void pd_gpio_enable_openbsd(const PDGPIOConnection *connection, bool on)
{
	struct Controller *controller = find(connection->controller);

	if (!controller || !controller->node.gpio)
		return;

	struct acpi_gpio *gpio = controller->node.gpio;
	IOInterruptState state = IOSimpleLockLockDisableInterrupt(controller->lock);
	(on ? gpio->intr_enable : gpio->intr_disable)(gpio->cookie, connection->pin);
	IOSimpleLockUnlockEnableInterrupt(controller->lock, state);
}
