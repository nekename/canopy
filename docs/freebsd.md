# FreeBSD's drivers

FreeBSD's drivers are compiled into kernel extensions. `upstream/freebsd` only records which commit to use, that of release 15.2; `packages/kexts/freebsd.sh` fetches the parts that are needed, along with those of FreeBSD's tools and libraries that [packages](packages.md) use, and applies `patches/freebsd/sys`. One patch there keeps USB transfers to 64 KB, as longer ones to USB 3 disks never finish in QEMU. The others are for [input](#input), [sound](#sound), [raw HID devices](#usb-and-raw-hid-devices) and [Wi-Fi](#wi-fi).

PDFreeBSDKPI, from PureDarwin, provides the kernel interfaces they call: [Haiku's compatibility layer](https://github.com/haiku/haiku/tree/master/src/libs/compat/freebsd_network) for FreeBSD network drivers, running on XNU through PureDarwin's glue. Canopy [patches it](extensions.md#patches), and adds what storage, USB, input and sound need, as Haiku's layer is made for network cards. It presents one processor to drivers and calls interrupt handlers on threads.

## Peripherals

`packages/kexts/FreeBSDPeripherals` has the drivers for storage, USB, [USB network adapters](#usb-network-adapters), [input devices](#input) and [sound cards](#sound). They are in one extension because they share FreeBSD's USB stack. It adds what they need beyond the layer:

- `compat/` fills in definitions that the layer lacks, and corrects its error numbers, which are Haiku's. FreeBSD's own headers are searched last.
- `disk.c` stands in for GEOM. Every FreeBSD disk driver publishes its disks through `disk_create`, so this is the only connection that further drivers need. Each disk is opened on a thread of its own, as FreeBSD learns the size of many only then.
- `kernel.c` has the remaining kernel functions that they call.
- `drivers.c` lists the drivers. Each names the bus that its devices are on: `pci`, or another driver such as `ahci`, which provides ports.
- `FreeBSDPeripherals.cpp` attaches drivers to PCI devices and publishes the disks as `IOBlockStorageDevice`. `iokit.h` is what the two sides call of each other.

Drivers can call each other's methods, as virtio's do. FreeBSD generates the functions for this from `*_if.m` files, which `packages/kexts/freebsd.sh` does too, with a number for each method.

## Storage

SATA and SCSI disks go through CAM, FreeBSD's layer for disk protocols, which finds them after their controller has attached. So do USB disks.

USB comes with FreeBSD's whole USB stack, but only with its drivers for disks, network adapters, input devices and sound cards. Devices can be plugged in and unplugged at any time. Unplugging a disk that is still open holds up the other devices of its controller until it is closed, as in FreeBSD. USB disks that only offer the newer UAS protocol are not supported.

## Input

Keyboards, mice, touchpads and the like are in `/dev/input` with the interface of Linux's evdev, which libinput reads.

- `nodes.cpp` and `nodes.c` connect FreeBSD's character devices to XNU's. Each open file has a device number of its own, whose low 10 bits are the same for every file of a device. Programs only see the number of the node. The sysctls in `kern.evdev.input` describe the devices, as on FreeBSD.
- `console.c` types on the text console, with the US layout, while no program has a device in `/dev/input` open.
- `ps2.c` attaches PS/2 keyboards and mice to the controller that PDACPIPlatform finds.
- Patch 0008 ends each group of events with the value that Linux uses. libinput ignored everything from touchpads without it.
- [I2C](#touchpads-and-touchscreens-on-i2c) devices have a bus of their own, `i2c.c`.

| Drivers | Devices | State |
| --- | --- | --- |
| hkbd, hms | USB keyboards and mice | Work, including unplugging them while in use |
| atkbd, psm | PS/2 keyboards, mice and touchpads | Work with QEMU's keyboard and mouse |
| hmt, hconf, bcm5974 | USB touchpads and touchscreens, and Apple's touchpads | Only built |
| ig4, iichid, with hmt and hconf | Touchpads and touchscreens connected through I2C, as in most recent laptops | [Work with simulated devices](#touchpads-and-touchscreens-on-i2c), not tried on real hardware |
| ietp | Elan's I2C touchpads that do not follow Microsoft's standard | Only built |
| hcons | Media keys | Works with Bluetooth |
| hpen, hsctrl | USB pens and power keys | Only built |
| hgame, ps4dshock, ps5dsense, xb360gp | Game controllers | Only built |

- Apple's touchpads from before 2008 do not work.
- Workarounds that FreeBSD applies to the PS/2 controllers of some older Chromebooks and ThinkPads are left out.

### Touchpads and touchscreens on I2C

ig4 drives the I2C controllers of Intel's and AMD's chipsets, and iichid the devices that speak HID over I2C. They feed the same drivers as USB devices. PureDarwin has drivers for this too, but those lead to Apple's HID classes instead of `/dev/input`, and need two more extensions.

- PDACPIPlatform finds the devices through ACPI, turns them on, and describes them to `i2c.c`, which stands in for FreeBSD's I2C bus and for ACPICA. Only controllers with such a device are used.
- Interrupts come from the I/O APIC or a pin of a GPIO controller: AMD's through PureDarwin's driver, and Intel's through [OpenBSD's drivers](extensions.md#gpio-controllers).
- Devices whose interrupt cannot be used are asked for input 80 times a second while touched, and 10 times otherwise. Patch 0009 also does this if a device does not answer its reset with an interrupt within 5 seconds, as when the firmware describes the interrupt wrongly. Starting takes that much longer then.
- Controllers on PCI are only found on its first bus, where Intel's are. Those of other manufacturers do not work.
- The log says that the controller uses MSI, which is a mistake in FreeBSD's message.

No real hardware has been tried. QEMU has no such devices, so they were tested with a model added to it for this purpose, which has the registers of the controllers, a bus at 400 kHz, and the descriptors of a Synaptics touchpad and an Elan touchscreen. libinput saw moving, tapping with one and two fingers, scrolling, clicking and touching with two fingers in each of these cases:

| Controller | Interrupt |
| --- | --- |
| Intel's (Sunrise Point) on PCI | Intel's GPIO controller (Sunrise Point-LP), the I/O APIC, none, and one that never fires |
| AMD's (AMDI0010), described by ACPI | AMD's GPIO controller, and the I/O APIC |

The other controllers that ig4 knows, and OpenBSD's GPIO drivers for Atoms, have only been built.

## USB and raw HID devices

Programs can also talk to devices themselves, through the same nodes as on FreeBSD:

| Nodes | Purpose | Who may use them | State |
| --- | --- | --- | --- |
| `/dev/hidraw*` | HID devices of any kind, such as key pads with displays, lights and fan controllers | Group `admin`, and only root for keyboards and mice, which would show what others type | Work |
| `/dev/u2f/*` | Security keys | Group `admin` | Only built |
| `/dev/uinput` | Virtual input devices | Root | Works |
| `/dev/vhid` | HID devices that a program provides, for [Bluetooth](bluetooth.md). Canopy's own (`vhid.c`) | Root | Works |
| `/dev/ugen*`, `/dev/usb/*`, `/dev/usbctl` | Any USB device, through libusb | Root | Work. Isochronous transfers have not been tested |

[hidapi and libusb](libraries.md) use them, and `usbconfig` lists and configures USB devices. The sysctls in `dev` say which device a node belongs to, as on FreeBSD, but only have its description, parent and location.

- Patch 0010 makes endpoints work again after a program has closed them, which QEMU's controller needs.
- Patch 0003 gives the group `admin` access to HID devices, which only root has on FreeBSD.
- Programs get what a driver copies to and from them through `pdos_copyin` and `pdos_copyout`, as the layer's own `copyin` and `copyout` do not check addresses.

Tested in QEMU with a USB keyboard and tablet: listing them with hidapi, also as an administrator who is not root, reading descriptors and input, writing output reports, unplugging a device while a program reads from it and plugging it in again, and reading from a virtual keyboard. Control, bulk and interrupt transfers were tested with an emulated Bluetooth controller.

## Sound

FreeBSD's sound drivers come with its layer for playing, recording and mixing. Programs find them as FreeBSD's `/dev/dsp0`, `/dev/mixer0` and so on, and `/dev/sndstat`, which [PipeWire](desktop.md#sound) uses for the desktop.

- `compat/sound.h` and `sound.c` have what the drivers expect beyond the others. Their mixers and channels are objects with methods that are no devices, and sound devices are numbered from 0.
- `/dev/sndstat` always gives the long list, as there are no sysctls to tell which card a device belongs to.

| Drivers | Devices | State |
| --- | --- | --- |
| snd_hda | HD Audio, as in most computers since 2005 | Works with QEMU's intel-hda. Recording gives silence, as QEMU had nothing to record |
| snd_uaudio | USB headsets, microphones and speakers | Playing works with QEMU's USB sound card, which cannot record |
| snd_ich, snd_es137x | Intel's AC'97 controllers, and Ensoniq's AudioPCI | Playing works with QEMU's AC97 and ES1370. Recording has not been tested |
| snd_als4000, snd_atiixp, snd_cmi, snd_cs4281, snd_csa, snd_emu10k1, snd_emu10kx, snd_envy24, snd_envy24ht, snd_fm801, snd_hdsp, snd_hdspe, snd_maestro3, snd_neomagic, snd_solo, snd_t4dwave, snd_via8233, snd_via82c686, snd_vibes | Other PCI sound cards | Only built |

- Laptops whose speakers or microphones are on I2C, SoundWire or Intel's DSP instead of HD Audio have no sound.
- HDMI and DisplayPort outputs have not been tested.
- The patch keeps cards from playing only noise if they run at another rate than the mixer.
- USB devices for MIDI have not been tested, and there is no `/dev/dsp` for the default device.

## Network

`packages/kexts/FreeBSDNetwork` has the drivers for wired network cards. PureDarwin's Ethernet class presents them to I/O Kit, so the extension needs only `drivers.c`, the list of drivers, and `compat/freebsd.h`, for what the layer lacks. This includes PureDarwin's headers for its own ports of atlantic, igc, ix and re. The drivers themselves are FreeBSD's. Drivers based on iflib, FreeBSD's framework for network drivers, use the layer's version of it. virtio is built with the files in `virtio/` and those for FreeBSDPeripherals, whose disks use it too.

| Drivers | Hardware | State |
| --- | --- | --- |
| em, igb | Intel, up to 1 Gb/s | Work with QEMU's e1000 (82540EM), e1000e (82574L) and igb (82576) |
| fxp | Intel, 100 Mb/s | Works with QEMU's i82557b. Its i82559c and i82801 lack features of the hardware that the driver uses |
| re | Realtek, up to 2.5 Gb/s | Works with QEMU's rtl8139 |
| vmx, vtnet, le | VMware, virtio and AMD PCnet, as in virtual machines | Work |
| dc | DEC Tulip and similar | Sends but does not receive with QEMU's tulip, for unknown reasons |
| igc, ix, ixl, igbv | Intel, 2.5 Gb/s, 10 Gb/s, up to 40 Gb/s, and virtual functions | Only built |
| rge (from OpenBSD, through FreeBSD) | Realtek, 2.5 to 10 Gb/s | Only built |
| atlantic | Aquantia and Marvell, up to 10 Gb/s | Only built |
| bge, bce, bfe | Broadcom | Only built |
| msk, sk | Marvell Yukon and SysKonnect | Only built |
| ae, age, alc, ale | Atheros and Attansic | Only built |
| et, jme, nfe, nge, rl, sge, sis, ste, stge, vge, vr, xl | Agere, JMicron, NVIDIA, National Semiconductor, Realtek, SiS, Sundance, VIA, 3Com | Only built |

Tested in QEMU with four CPUs, by sending and receiving 128 MB each over four TCP connections at once, and with three cards in one machine.

- Every packet is copied in each direction, and the kernel does checksums and segmentation itself.
- Packets are limited to 1500 bytes, without jumbo frames.
- Only one port of a card with two msk or sk ports is available.
- Virtual functions cannot be created.
- FreeBSD's drivers for server cards that need its Linux layer or firmware files, such as bnxt, ice and mlx5, are left out.

### USB network adapters

These are in FreeBSDPeripherals, with the USB stack. They create their interfaces through FreeBSD's `usb_ethernet.c`, and `network.c` has PureDarwin's Ethernet class present each of them. Patch 0022 for the layer lets that class take an interface that exists already.

| Drivers | Hardware | State |
| --- | --- | --- |
| urndis | Android phones that share their connection, and other devices with Microsoft's RNDIS | Works with QEMU's adapter |
| cdce | Devices with the standard protocols CDC Ethernet and NCM | Works with QEMU's adapter, for CDC Ethernet |
| ure | Realtek RTL8152 to RTL8156, as in most docks and adapters | Only built |
| axge, axe | ASIX, 1 Gb/s and 100 Mb/s | Only built |
| muge, smsc | Microchip and SMSC LAN7800 and LAN9500 | Only built |
| ipheth | iPhones that share their connection | Only built |
| aue, cdceem, cue, kue, mos, rue, udav | Older adapters, and CDC EEM | Only built |

Tested in QEMU: transferring 60 MB and comparing the checksum, unplugging and plugging in an adapter 12 times during transfers, changing it from RNDIS to CDC Ethernet, and two adapters next to a PCI card.

- iPhones only share their connection with computers that they trust, and Canopy lacks the program that asks them to.
- Mobile broadband modems work only if they act as a network adapter. FreeBSD's drivers for others, umb, uhso and usie, are left out, as their interfaces are not Ethernet.

## Wi-Fi

`packages/kexts/FreeBSDWireless` has three drivers that FreeBSD takes from Linux. They run on PDLinuxKPI, PureDarwin's port of FreeBSD's LinuxKPI, which also contains net80211, FreeBSD's implementation of Wi-Fi. iwlwifi also uses two small files from PureDarwin's own port of it. PureDarwin's other Wi-Fi drivers, some of which come from OpenBSD, are not used. Their firmware is in the packages `firmware-iwlwifi` and `firmware-rtw`, with its licences in `/usr/share/licenses`.

| Drivers | Hardware | State |
| --- | --- | --- |
| iwlwifi | Intel, from the 7260 and 3160 of 2013 to Wi-Fi 7 | Only built |
| rtw88 | Realtek RTL8723DE, RTL8821CE, RTL8822BE and RTL8822CE | Only built |
| rtw89 | Realtek RTL8851BE, RTL8852AE, RTL8852BE, RTL8852BTE, RTL8852CE and RTL8922AE | Only built |

- `Controller.cpp` extends PureDarwin's Ethernet class with net80211's ioctls, as on FreeBSD. Only root may change settings or read keys. It copies their data, because the layer does not check addresses.
- net80211's events are kernel events with the vendor `org.freebsd.net80211`, as XNU uses the numbers of FreeBSD's routing messages for others. Their data is the index of the interface, followed by what FreeBSD sends.
- The patch for rtw88 is for cards that are not behind a bridge. Patch 0021 for PureDarwin's layer lets extensions extend its class and pass on events.
- `pd_wlan_debug` in the boot arguments, along with `fbsdkpi_debug=1`, selects net80211's messages for the log.
- Management frames are protected (802.11w), as WPA3 requires. FreeBSD has only begun with this; patch 0023 for the layer is its work so far, and 0024 adds the rest: once the keys are set, deauthentication, disassociation and most action frames are ignored unless they are encrypted or, for those to groups, carry a valid BIP-CMAC-128 element. SA Query is answered, and used when an access point says without protection that it does not know us.
- For WPA3, patch 0025 lets a program exchange SAE's authentication frames through the ioctls `IEEE80211_IOC_EXTAUTH` and `IEEE80211_IOC_AUTHFRAME` and an event. net80211 accepts no other authentication meanwhile.
- Patch 0026 offers both with every driver that runs on LinuxKPI and supports protected frames, as all three do. net80211 encrypts in software. If a driver is made to do it (`lkpi_hwcrypto`), WPA3 is not offered.
- FreeBSD reaches the speeds of Wi-Fi 5 at most.
- Cards connected through USB or SDIO, and those from other manufacturers, do not work.

QEMU has no Wi-Fi card, and no real one has been tested, so patch 0026 is only built. The path from net80211 to programs was tested with FreeBSD's simulated card, wtap, which is not included, against `hostapd` on Linux's simulated card:

- [connecting](network.md#wi-fi) and exchanging packets with WPA3 (with hash-to-element, and with only the older method), mixed WPA2 and WPA3, WPA2 with and without protected frames, and open networks, and wrong passwords for WPA3 and WPA2
- ignoring forged deauthentication, disassociation and action frames, a replayed deauthentication of the group, and a forged success of open authentication during SAE
- obeying the access point's own deauthentication, to us and to the group, also after it changed the group's keys
- SA Query in both directions, and connecting again after the access point restarted or while it still believed us to be connected

## What has been tested

Storage was tested in QEMU, by writing a pattern, reading it back and comparing it with the image on the host. The drivers for ahci, nvme, virtio, pvscsi, mpt, sym, xhci, ehci and uhci were tested with four CPUs, the others with one. For CD drives this includes ejecting and inserting discs, and for USB disks plugging them in and unplugging them, also while in use. CD drives, SD cards, ohci, mfi and plugging in USB disks have not been tested again since the drivers were updated from FreeBSD 14.3.

| Drivers | State |
| --- | --- |
| ahci, nvme, virtio_blk, virtio_scsi, pvscsi, mpt, sym | Work |
| xhci, ehci, uhci, with umass | Work, also for the root filesystem |
| ohci, with umass | Reads work. Larger writes are untested, as QEMU 10.0.13 stops the controller after 32 packets |
| mfi | Works until QEMU's controller stops replying after about 9 MB, and only with changes to the driver for how QEMU differs from the hardware |
| sdhci (SD cards) | Works, but only with changes to the driver for how QEMU differs from the hardware |
| aac, aacraid, ciss, mpi3mr, mpr, mps, mrsas, mvs, siis, smartpqi | Only built, as QEMU has no such hardware |

Tunables such as `hw.nvme.io_entries` are read from the boot arguments. Device nodes are only provided for input, sound and USB devices. Messages about devices that come and go, which FreeBSD's devd passes on to programs, are kernel events with the vendor `org.freebsd.devctl`.

The kernel collection is linked even if an extension uses a symbol that nothing defines, and calling it panics. Check for these when adding a driver.
