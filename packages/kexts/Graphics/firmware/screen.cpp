#include <IOKit/IOPlatformExpert.h>
#include <IOKit/pci/IOPCIDevice.h>

#include "screen.h"

int firmware_screen(void *pci, struct screen *screen)
{
	IOPCIDevice *card = static_cast<IOPCIDevice *>(pci);
	PE_Video video;

	// The console may be off, or in the memory of another card whose driver has started.
	if (IOService::getPlatform()->getConsoleInfo(&video) != kIOReturnSuccess || video.v_depth != 32)
		return -1;
	*screen = { video.v_baseAddr & ~3UL, (unsigned)video.v_width, (unsigned)video.v_height, (unsigned)video.v_rowBytes };
	for (unsigned i = 0; i < card->getDeviceMemoryCount(); i++) {
		IODeviceMemory *memory = card->getDeviceMemoryWithIndex(i);

		if (screen->address - memory->getPhysicalAddress() < memory->getLength())
			return 0;
	}
	return -1;
}
