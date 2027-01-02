# Kernel extensions

XNU contains no hardware drivers. Everything beyond the CPU comes from extensions, which `packages/kexts/build.sh` builds. They are [packages](packages.md#kernel), and are linked with the kernel into one file on the machine.

| Extension | Purpose | Source |
| --- | --- | --- |
| corecrypto | Cryptography and random numbers ([not secure](corecrypto.md)) | PureDarwin's corecrypto fork |
| amfi | Stand-in for Apple's code-signing policy ([enforces nothing](code-signing.md)) | PureDarwin |
| pthread | Kernel side of threads and work queues | Apple |
| IOACPIFamily | Base classes for ACPI devices | Apple |
| PDACPIPlatform | Platform driver: finds CPUs and devices through ACPI, handles power and NVRAM | PureDarwin, built on [uACPI](https://github.com/uACPI/uACPI), with [GPIO drivers](#gpio-controllers) from OpenBSD |
| PDSPIFamily | SPI bus support, whose headers PDACPIPlatform uses | PureDarwin |
| AppleAPIC | Interrupt controllers | Apple |
| IOPCIFamily | PCI buses and devices | Apple |
| AppleI386PCI | PCI host bridge | Apple |
| IOStorageFamily | Disks and partitions | Apple |
| IONetworkingFamily | Network interfaces, which PDFreeBSDKPI links against | Apple |
| PDFreeBSDKPI | [FreeBSD's kernel interfaces](freebsd.md) for its drivers | [Haiku](https://github.com/haiku/haiku/tree/master/src/libs/compat/freebsd_network), ported by PureDarwin |
| FreeBSDNetwork | [Wired network cards](freebsd.md#network), including virtual ones | FreeBSD, unmodified |
| FreeBSDWireless | [Wi-Fi cards](freebsd.md#wi-fi) from Intel and Realtek | Linux, ported by FreeBSD, with a small patch |
| FreeBSDPeripherals | [Storage controllers](freebsd.md#storage): NVMe, SATA, SCSI, SAS, RAID, SD, USB and virtio, with their CD drives. Also [USB network adapters](freebsd.md#usb-network-adapters), [input devices](freebsd.md#input) and [sound cards](freebsd.md#sound) | [FreeBSD](https://github.com/freebsd/freebsd-src), with small patches |
| PDLinuxKPI, PDDRM and drivers | [Graphics](graphics.md) | Linux and FreeBSD, ported by PureDarwin, apart from [two drivers](graphics.md) |
| zfs | [Root filesystem](zfs.md) | [OpenZFS on macOS](https://github.com/openzfsonosx/openzfs-fork), unmodified |
| msdosfs | FAT12, FAT16 and FAT32, such as the EFI system partition ([tools](userland.md)) | Apple, unmodified |
| PDEventFD | Event counters for [Linux programs](linux.md), at `/dev/eventfd` | PureDarwin |

macOS loads msdosfs through a daemon when it is first needed. On Canopy, `packages/kexts/msdosfs/CMakeLists.txt` adds an entry to its property list that makes the kernel start it at boot.

They are built with PureDarwin's CMake functions. Apple's are from the macOS 26.5 release, except for IOACPIFamily, AppleAPIC and AppleI386PCI, which it has not published for years.

## Patches

| Project | Changes |
| --- | --- |
| amfi | Setuid programs ignore dyld's variables (see [code-signing.md](code-signing.md)) |
| AppleAPIC | Connection to the CPU's interrupt controller, which Apple's closed platform driver makes on macOS, and locking around register access (both from PureDarwin) |
| PDACPIPlatform | Descriptions of [I2C touchpads and touchscreens](freebsd.md#touchpads-and-touchscreens-on-i2c) for FreeBSD's drivers, which it turns on, and interrupts for them, also through pins of GPIO controllers |
| IOPCIFamily | Three return statements that stock clang rejects, and the sizes of device memory that firmware has already placed (from PureDarwin) |
| AppleI386PCI | A port to 64 bits and the current IOPCIFamily, including message-signalled interrupts, which IOPCIFamily leaves to Apple's closed ACPI driver, and a lock shared with PDACPIPlatform (from PureDarwin) |
| IONetworkingFamily | Error numbers for packets that could not be sent (from PureDarwin), and names for interfaces (`en0`, `en1`), which configd gives them on macOS. They are numbered in the order in which their drivers start, so with several cards the numbers can change |
| PDFreeBSDKPI | The size of device registers, which it reported as zero, drivers that provide a bus, such as a disk controller with ports, interrupts that have both a filter and a handler or share a line, copies of DMA tags, DMA tags of a bus further up, the order in which drivers are preferred, 28 instead of 8 PCI devices, private data for drivers while they are probed, a global lock that a thread can take more than once, message-signalled interrupts of the kind that the driver asks for, and in the Ethernet class, separate buffers for receive queues and a count of packets sent. [graphics.md](graphics.md) has those for graphics |
| PDEventFD | Report every write to those who wait for edges, as Linux does |

## GPIO controllers

Touchpads often interrupt the processor through a pin of the chipset. PDACPIPlatform has a driver for AMD's controllers, and `packages/kexts/PDACPIPlatform` adds OpenBSD's for Intel's: pchgpio, aplgpio, bytgpio, chvgpio and glkgpio. They are unmodified and have a permissive licence, unlike Linux's, which are under the GPL. `upstream/openbsd` only records which commit to use.

- `openbsd.h` has the parts of OpenBSD's kernel interface that they call, and `OpenBSDGPIO.cpp` the functions. It attaches a driver when a device asks for the first pin of its controller, and leaves other controllers as the firmware set them up.
- Events of ACPI that reach Intel's controllers through pins are not handled.
- As on OpenBSD, the drivers for Atoms panic if the firmware names a pin that does not exist.
