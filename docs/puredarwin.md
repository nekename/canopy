# What comes from PureDarwin

Canopy has its own build system and takes Apple's code from Apple, but it relies on [PureDarwin](https://puredarwin.org/) for much of what Apple does not publish, and for running other systems' drivers and programs on XNU. The submodule `upstream/PureDarwin` records the revision that is used.

| Part | From PureDarwin | What Canopy adds |
| --- | --- | --- |
| [Kernel](kernel.md) and [basic extensions](extensions.md) | The platform driver, the stand-in for Apple's code-signing policy, the corecrypto fork, headers that Apple does not publish, the tools that link the kernel and its extensions, and the patches marked as PureDarwin's | Patches, apart from those marked as coming from elsewhere |
| [Layer for drivers](freebsd.md) | PDFreeBSDKPI, which is Haiku's layer for FreeBSD's network drivers with PureDarwin's glue for XNU, and PDLinuxKPI, a port of FreeBSD's LinuxKPI and net80211 | Patches, such as for drivers that provide a bus, interrupts and DMA |
| [Wired network](freebsd.md#network) | The class that presents cards to I/O Kit, and definitions from its own ports of some of the drivers | The drivers, directly from FreeBSD |
| [Wi-Fi](freebsd.md#wi-fi) | The same class, and two files from its port of iwlwifi | iwlwifi, rtw88 and rtw89, directly from FreeBSD, and FreeBSD's interface for programs. PureDarwin's other Wi-Fi drivers are not used |
| [Bluetooth](bluetooth.md) | pdbluetoothd | A connection to FreeBSD's USB stack and input drivers, firmware, and pairing in the desktop's settings |
| [Storage, USB, input and sound](freebsd.md#peripherals) | Only the layer, and the class for USB network adapters | FreeBSD's drivers with CAM and its USB, input and sound stacks, a stand-in for GEOM, and the connection to I/O Kit and `/dev` |
| [Graphics](graphics.md) | The ports of Linux's shared graphics code, i915, amdgpu, radeon and nouveau, and `/dev/dri` | VirtIOGPU, FirmwareDisplay, the console and patches |
| [Linux programs](linux.md) | elftrans and PDEventFD | Patches, the list of programs on the desktop, and installing them with `pkg` |
| [Libraries](libraries.md) | Foundation and parts of [CoreFoundation](corefoundation.md), CoreServices, CFNetwork, libcompression, and parts of Security, SystemConfiguration and [libSystem](libsystem.md) | What these lack |
