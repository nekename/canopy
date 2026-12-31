// Lights the displays of a graphics card when its driver starts, and moves the kernel's text console to the first one.
// Takes the place of PureDarwin's class of this name, which is for macOS's IOGraphicsFamily.
#include <IOKit/IOLib.h>
#include <IOKit/IOPlatformExpert.h>
#include <IOKit/IOService.h>
#include <pexpert/pexpert.h>

#include "pd_drm_fb.h"

class PDDRMFramebuffer : public IOService
{
	OSDeclareDefaultStructors(PDDRMFramebuffer)

public:
	bool start(IOService *provider) override;

private:
	static void showConsole(void *);
};

OSDefineMetaClassAndStructors(PDDRMFramebuffer, IOService)

bool PDDRMFramebuffer::start(IOService *provider)
{
	struct pd_drm_fb_info info;

	// Cards without displays, or behind another card of the same driver, are only used by programs.
	if (!IOService::start(provider) || !pd_drm_fb || pd_drm_fb->setup(&info) != 0)
		return false;
	pd_drm_fb->changed = showConsole;
	pd_drm_fb->changed_context[0] = this;
	showConsole(this);
	registerService();
	return true;
}

// Also called when a display was connected or disconnected
void PDDRMFramebuffer::showConsole(void *)
{
	IOPlatformExpert *platform = getPlatform();
	struct pd_drm_fb_info info;
	PE_Video video = {};

	if (pd_drm_fb->on_screen(0, &info) != 0 || info.phys == 0)
		return;
	// The address is a virtual one if the driver's memory is not contiguous. Bit 0 marks physical ones, which the
	// console maps.
	video.v_baseAddr = info.phys >= VM_MIN_KERNEL_ADDRESS ? info.phys : info.phys | 1;
	video.v_rowBytes = info.pitch;
	video.v_width = info.width;
	video.v_height = info.height;
	video.v_depth = 32;
	video.v_scale = kPEScaleFactor1x;
	platform->setConsoleInfo(&video, kPEReleaseScreen);
	platform->setConsoleInfo(nullptr, kPETextMode);
	platform->setConsoleInfo(nullptr, kPEAcquireScreen);
}
