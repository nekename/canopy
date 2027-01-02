// Presents FreeBSD's drivers to I/O Kit: gives them the machine's controllers and publishes the disks and network
// interfaces that they find.
#include <IOKit/IOKitKeys.h>
#include <IOKit/IOInterruptEventSource.h>
#include <IOKit/IOLib.h>
#include <IOKit/IOMemoryDescriptor.h>
#include <IOKit/IOPlatformExpert.h>
#include <IOKit/IOWorkLoop.h>
#include <IOKit/pci/IOPCIDevice.h>
#include <IOKit/storage/IOBlockStorageDevice.h>
#include <IOKit/storage/IOBlockStorageDriver.h>
#include <IOKit/storage/IOStorageDeviceCharacteristics.h>
#include <sys/sysctl.h>

#include "PDFBSDEthernet.h"
#include "pd_fbsd_attach.h"
#include "pd_fbsd_driver.h"
#include "pd_fbsd_xnu.h"
#include "iokit.h"

// The controller being attached. The layer attaches one at a time.
static IOService *attaching;

class FreeBSDPeripheralController : public IOService
{
	OSDeclareDefaultStructors(FreeBSDPeripheralController)

public:
	bool start(IOService *provider) override;
	void systemWillShutdown(IOOptionBits specifier) override;

	struct i2c_device *devices; // that an I2C controller has

private:
	void *device;
};

OSDefineMetaClassAndStructors(FreeBSDPeripheralController, IOService)

bool FreeBSDPeripheralController::start(IOService *provider)
{
	IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);

	if (!pci || !IOService::start(provider))
		return false;
	if (!pci->open(this))
		return false;
	pci->setMemoryEnable(true);
	pci->setBusMasterEnable(true);

	pdos_xnu_init();
	pd_fbsd_driver_enter(pd_fbsd_driver_record());
	attaching = this;
	device = pd_fbsd_attach_pci_device(pci);
	attaching = nullptr;
	pd_fbsd_driver_leave();
	if (!device) {
		pci->close(this);
		return false;
	}
	registerService();
	return true;
}

void FreeBSDPeripheralController::systemWillShutdown(IOOptionBits specifier)
{
	static bool done;

	if (!done) {
		done = true;
		compat_shutdown();
	}
	pd_fbsd_shutdown_device(device);
	IOService::systemWillShutdown(specifier);
}

// The controllers that have HID devices, such as touchpads. Others are left alone.
class FreeBSDI2CController : public FreeBSDPeripheralController
{
	OSDeclareDefaultStructors(FreeBSDI2CController)

public:
	IOService *probe(IOService *provider, SInt32 *score) override;
	bool start(IOService *provider) override;
};

OSDefineMetaClassAndStructors(FreeBSDI2CController, FreeBSDPeripheralController)

void *compat_i2c_controller;

const struct i2c_device *compat_i2c_devices(void)
{
	return ((FreeBSDPeripheralController *)attaching)->devices;
}

IOService *FreeBSDI2CController::probe(IOService *provider, SInt32 *score)
{
	IOPCIDevice *pci = OSDynamicCast(IOPCIDevice, provider);
	// PCI devices can be found before ACPI's.
	OSDictionary *ready = resourceMatching("PDACPII2C");
	IOService *resource = waitForMatchingService(ready, 10 * NSEC_PER_SEC);
	OSIterator *children = getPlatform()->getClientIterator();

	while (OSObject *child = resource && children ? children->getNextObject() : nullptr) {
		IOService *service = OSDynamicCast(IOService, child);
		OSNumber *address = service ? OSDynamicCast(OSNumber, service->getProperty("i2c-address")) : nullptr;
		OSNumber *descriptor = service ? OSDynamicCast(OSNumber, service->getProperty("hid-descr-addr")) : nullptr;
		if (!address || !descriptor)
			continue;
		if (pci) {
			OSNumber *slot = OSDynamicCast(OSNumber, service->getProperty("pci-address"));
			if (!slot || pci->getBusNumber() != 0 ||
			    slot->unsigned32BitValue() != (UInt32)(pci->getDeviceNumber() << 16 | pci->getFunctionNumber()))
				continue;
		} else {
			OSObject *path = service->getProperty("controller");
			if (!path || service->getProperty("pci-address") || !path->isEqualTo(provider->getProperty("acpi-path")))
				continue;
		}

		struct i2c_device *device = IOMallocType(struct i2c_device); // kept for the drivers
		OSString *uid = OSDynamicCast(OSString, service->getProperty("uid"));
		device->next = devices;
		device->service = service;
		strlcpy(device->name, service->getName(), sizeof(device->name));
		strlcpy(device->uid, uid ? uid->getCStringNoCopy() : "0", sizeof(device->uid));
		device->address = address->unsigned32BitValue();
		device->descriptor = descriptor->unsigned32BitValue();
		if (OSData *timings = OSDynamicCast(OSData, service->getProperty("SSCN")))
			memcpy(device->standard, timings->getBytesNoCopy(), sizeof(device->standard));
		if (OSData *timings = OSDynamicCast(OSData, service->getProperty("FMCN")))
			memcpy(device->fast, timings->getBytesNoCopy(), sizeof(device->fast));
		devices = device;
	}
	OSSafeReleaseNULL(children);
	OSSafeReleaseNULL(resource);
	OSSafeReleaseNULL(ready);
	return devices ? FreeBSDPeripheralController::probe(provider, score) : nullptr;
}

bool FreeBSDI2CController::start(IOService *provider)
{
	if (OSDynamicCast(IOPCIDevice, provider))
		return FreeBSDPeripheralController::start(provider);
	if (!IOService::start(provider))
		return false;

	pdos_xnu_init();
	pd_fbsd_driver_enter(pd_fbsd_driver_record());
	attaching = this;
	compat_i2c_controller = provider;
	pd_fbsd_attach_pci_device(nullptr);
	compat_i2c_controller = nullptr;
	attaching = nullptr;
	pd_fbsd_driver_leave();
	return true;
}

const char *compat_i2c_controller_name(void)
{
	return ((IOService *)compat_i2c_controller)->getName();
}

void *compat_i2c_registers(unsigned long *size)
{
	IOMemoryMap *map = ((IOService *)compat_i2c_controller)->mapDeviceMemoryWithIndex(0);

	if (!map)
		return nullptr;
	*size = map->getLength();
	return (void *)map->getVirtualAddress();
}

struct Interrupt {
	IOWorkLoop *loop;
	IOInterruptEventSource *source;
};

// A thread each, as a device waits for interrupts of its controller while it handles one of its own.
void *compat_interrupt(void *service, void (*handler)(void *), void *arg)
{
	IOService *provider = (IOService *)service;
	IOInterruptEventSource *source = IOInterruptEventSource::interruptEventSource(provider, provider, 0,
	    ^(IOInterruptEventSource *, int) { handler(arg); });
	IOWorkLoop *loop = source ? IOWorkLoop::workLoop() : nullptr;

	if (!loop || loop->addEventSource(source) != kIOReturnSuccess) {
		OSSafeReleaseNULL(loop);
		OSSafeReleaseNULL(source);
		return nullptr;
	}

	struct Interrupt *interrupt = IOMallocType(struct Interrupt);
	*interrupt = { loop, source };
	source->enable();
	return interrupt;
}

void compat_interrupt_stop(void *cookie)
{
	struct Interrupt *interrupt = (struct Interrupt *)cookie;

	interrupt->source->disable();
	interrupt->loop->removeEventSource(interrupt->source);
	OSSafeReleaseNULL(interrupt->source);
	OSSafeReleaseNULL(interrupt->loop);
	IOFreeType(interrupt, struct Interrupt);
}

class FreeBSDPS2Controller : public IOService
{
	OSDeclareDefaultStructors(FreeBSDPS2Controller)

public:
	bool start(IOService *provider) override;
};

OSDefineMetaClassAndStructors(FreeBSDPS2Controller, IOService)

void *compat_ps2;
static IOWorkLoop *ps2_loop;

bool FreeBSDPS2Controller::start(IOService *provider)
{
	if (!IOService::start(provider))
		return false;
	ps2_loop = IOWorkLoop::workLoop();

	pdos_xnu_init();
	pd_fbsd_driver_enter(pd_fbsd_driver_record());
	compat_ps2 = this;
	pd_fbsd_attach_pci_device(nullptr);
	compat_ps2 = nullptr;
	pd_fbsd_driver_leave();
	return true;
}

int compat_ps2_interrupt(int irq, void (*handler)(void *), void *arg)
{
	IOService *controller = (IOService *)compat_ps2;
	IOInterruptEventSource *source = IOInterruptEventSource::interruptEventSource(controller,
	    controller->getProvider(), irq, ^(IOInterruptEventSource *, int) { compat_run_with_giant(handler, arg); });

	if (!source || ps2_loop->addEventSource(source) != kIOReturnSuccess)
		return -1;
	source->enable();
	return 0;
}

class FreeBSDDisk : public IOBlockStorageDevice
{
	OSDeclareDefaultStructors(FreeBSDDisk)

public:
	bool initWithDisk(const struct storage_disk *info);
	void free() override;

	IOReturn doEjectMedia() override;
	void changed(const struct storage_disk *info);
	IOReturn doFormatMedia(UInt64) override { return kIOReturnUnsupported; }
	UInt32 doGetFormatCapacities(UInt64 *capacities, UInt32 max) const override;
	char *getVendorString() override { return const_cast<char *>(""); }
	char *getProductString() override { return info.product; }
	char *getRevisionString() override { return const_cast<char *>(""); }
	char *getAdditionalDeviceInfoString() override { return const_cast<char *>(""); }
	IOReturn reportBlockSize(UInt64 *size) override { *size = info.block_size; return kIOReturnSuccess; }
	IOReturn reportEjectability(bool *ejectable) override { *ejectable = info.removable; return kIOReturnSuccess; }
	IOReturn reportMaxValidBlock(UInt64 *block) override;
	IOReturn reportMediaState(bool *present, bool *changed) override;
	IOReturn reportRemovability(bool *removable) override { *removable = info.removable; return kIOReturnSuccess; }
	IOReturn reportWriteProtection(bool *isProtected) override;
	IOReturn doAsyncReadWrite(IOMemoryDescriptor *buffer, UInt64 block, UInt64 count,
	    IOStorageAttributes *attributes, IOStorageCompletion *completion) override;
	IOReturn doSynchronize(UInt64 block, UInt64 count, IOStorageSynchronizeOptions options) override;

private:
	struct Request {
		FreeBSDDisk *disk;
		IOMemoryDescriptor *buffer;
		IOMemoryMap *map;
		UInt64 size;
		bool flush;
		IOStorageCompletion completion;
	};

	struct storage_disk info;

	static void done(void *arg, int error);
};

OSDefineMetaClassAndStructors(FreeBSDDisk, IOBlockStorageDevice)

bool FreeBSDDisk::initWithDisk(const struct storage_disk *disk)
{
	if (!init(nullptr))
		return false;
	info = *disk;

	setProperty(kIOBlockStorageDeviceTypeKey, kIOBlockStorageDeviceTypeGeneric);
	setProperty(kIOMaximumByteCountReadKey, info.max_transfer, 64);
	setProperty(kIOMaximumByteCountWriteKey, info.max_transfer, 64);

	OSDictionary *device = OSDictionary::withCapacity(3);
	OSNumber *physical = OSNumber::withNumber(info.physical_block_size, 32);
	OSString *product = OSString::withCString(info.product);
	OSString *serial = OSString::withCString(info.serial);
	device->setObject(kIOPropertyPhysicalBlockSizeKey, physical);
	device->setObject(kIOPropertyProductNameKey, product);
	device->setObject(kIOPropertyProductSerialNumberKey, serial);
	setProperty(kIOPropertyDeviceCharacteristicsKey, device);
	OSSafeReleaseNULL(serial);
	OSSafeReleaseNULL(product);
	OSSafeReleaseNULL(physical);
	OSSafeReleaseNULL(device);
	return true;
}

// Requests hold a reference, so by now FreeBSD has none left to finish.
void FreeBSDDisk::free()
{
	if (info.disk)
		storage_disk_release(info.disk);
	IOBlockStorageDevice::free();
}

IOReturn FreeBSDDisk::doEjectMedia()
{
	if (storage_eject(info.disk))
		return kIOReturnNotPermitted;
	info.size = 0;
	return kIOReturnSuccess;
}

void FreeBSDDisk::changed(const struct storage_disk *disk)
{
	if (disk->size == info.size && disk->block_size == info.block_size && !info.removable)
		return;
	if (info.size)
		messageClients(kIOMessageMediaStateHasChanged, (void *)kIOMediaStateOffline);
	info = *disk;
	if (info.size)
		messageClients(kIOMessageMediaStateHasChanged, (void *)kIOMediaStateOnline);
}

UInt32 FreeBSDDisk::doGetFormatCapacities(UInt64 *capacities, UInt32 max) const
{
	if (capacities && max)
		capacities[0] = info.size;
	return 1;
}

IOReturn FreeBSDDisk::reportMaxValidBlock(UInt64 *block)
{
	*block = info.size / info.block_size - 1;
	return kIOReturnSuccess;
}

IOReturn FreeBSDDisk::reportMediaState(bool *present, bool *changed)
{
	*present = info.size != 0;
	*changed = false;
	return kIOReturnSuccess;
}

IOReturn FreeBSDDisk::reportWriteProtection(bool *isProtected)
{
	*isProtected = info.read_only;
	return kIOReturnSuccess;
}

void FreeBSDDisk::done(void *arg, int error)
{
	Request *request = (Request *)arg;
	FreeBSDDisk *disk = request->disk;

	if (request->flush && !error) {
		request->flush = false;
		storage_start(disk->info.disk, STORAGE_FLUSH, 0, nullptr, 0, done, request);
		return;
	}

	IOStorageCompletion completion = request->completion;
	UInt64 size = error ? 0 : request->size;

	OSSafeReleaseNULL(request->map);
	request->buffer->complete();
	IOFreeType(request, Request);
	IOStorage::complete(&completion, error ? kIOReturnIOError : kIOReturnSuccess, size);
	disk->release();
}

IOReturn FreeBSDDisk::doAsyncReadWrite(IOMemoryDescriptor *buffer, UInt64 block, UInt64 count,
    IOStorageAttributes *attributes, IOStorageCompletion *completion)
{
	bool write = buffer->getDirection() == kIODirectionOut;
	Request *request;

	if (isInactive())
		return kIOReturnNoMedia;

	IOReturn status = buffer->prepare();
	if (status != kIOReturnSuccess)
		return status;
	IOMemoryMap *map = buffer->map();
	if (!map) {
		buffer->complete();
		return kIOReturnNoMemory;
	}
	// Mappings are filled in as they are used, but the layer looks up the pages' addresses for DMA.
	volatile const char *data = (volatile const char *)map->getVirtualAddress();
	for (UInt64 offset = 0; offset < map->getLength(); offset += PAGE_SIZE)
		(void)data[offset];
	(void)data[map->getLength() - 1];

	request = IOMallocType(Request);
	request->disk = this;
	request->buffer = buffer;
	request->map = map;
	request->size = count * info.block_size;
	request->flush = write && attributes && (attributes->options & kIOStorageOptionForceUnitAccess);
	request->completion = *completion;
	retain();
	storage_start(info.disk, write ? STORAGE_WRITE : STORAGE_READ, block * info.block_size,
	    (void *)map->getVirtualAddress(), (uint32_t)request->size, done, request);
	return kIOReturnSuccess;
}

IOReturn FreeBSDDisk::doSynchronize(UInt64, UInt64, IOStorageSynchronizeOptions)
{
	struct Wait {
		IOLock *lock;
		bool done;
		int error;
	} wait = { IOLockAlloc(), false, 0 };

	if (isInactive()) {
		IOLockFree(wait.lock);
		return kIOReturnNoMedia;
	}
	storage_start(info.disk, STORAGE_FLUSH, 0, nullptr, 0, [](void *arg, int error) {
		Wait *wait = (Wait *)arg;

		IOLockLock(wait->lock);
		wait->error = error;
		wait->done = true;
		IOLockWakeup(wait->lock, wait, true);
		IOLockUnlock(wait->lock);
	}, &wait);
	IOLockLock(wait.lock);
	while (!wait.done)
		IOLockSleep(wait.lock, &wait, THREAD_UNINT);
	IOLockUnlock(wait.lock);
	IOLockFree(wait.lock);
	return wait.error ? kIOReturnIOError : kIOReturnSuccess;
}

void *compat_controller(void *pci)
{
	return pci ? ((IOPCIDevice *)pci)->getClient() : attaching;
}

void storage_disk_changed(void *handle, const struct storage_disk *info)
{
	((FreeBSDDisk *)handle)->changed(info);
}

void *storage_disk_found(const struct storage_disk *info)
{
	FreeBSDDisk *disk = OSTypeAlloc(FreeBSDDisk);

	if (!disk->initWithDisk(info) || !disk->attach((IOService *)info->controller))
		panic("FreeBSDPeripherals: cannot publish %s", info->product);
	disk->registerService();
	return disk;
}

void storage_disk_gone(void *handle)
{
	FreeBSDDisk *disk = (FreeBSDDisk *)handle;

	disk->terminate();
	disk->release();
}

void *network_found(void *interface, void *provider)
{
	FreeBSDUSBNetworkController *controller = OSTypeAlloc(FreeBSDUSBNetworkController);

	if (!controller->init(nullptr) || !controller->attach((IOService *)provider))
		panic("FreeBSDPeripherals: cannot publish a network interface");
	controller->setInterface(interface);
	if (!controller->start((IOService *)provider)) {
		controller->detach((IOService *)provider);
		OSSafeReleaseNULL(controller);
	}
	return controller;
}

void network_gone(void *handle)
{
	IOService *controller = (IOService *)handle;

	controller->terminate(kIOServiceSynchronous);
	controller->release();
}

void compat_time(long *seconds, long *nanoseconds)
{
	clock_sec_t sec;
	clock_nsec_t nsec;

	clock_get_calendar_nanotime(&sec, &nsec);
	*seconds = sec;
	*nanoseconds = nsec;
}

extern "C" unsigned long compat_physical_pages(void)
{
	uint64_t size = 0;
	size_t length = sizeof(size);

	sysctlbyname("hw.memsize", &size, &length, nullptr, 0);
	return size / PAGE_SIZE;
}
