# Images and boot loader

| Image | Packages | Console | Built with | Run with |
| --- | --- | --- | --- | --- |
| `out/server.img` | `packages/server.toml` | Serial port | `make image` | `make run` |
| `out/desktop.img` | `packages/desktop.toml`, which adds to the server's | Display | `make image IMAGE=desktop` | `make run IMAGE=desktop`, with its display at `vnc://localhost:5900` |

## Boot loader

GRUB loads the kernel collection from the EFI system partition with its `xnu_kernel64` command. Only UEFI on x86_64 is supported.

It is in the package `bootloader`, like everything else in `packages/bootloader`: the menu's configuration `grub.cfg`, its design, and two scripts. When `pkg` installs or updates the package, `/usr/libexec/update-bootloader` copies the files that have changed to the EFI system partition. `/usr/libexec/mount-efi` finds that partition, also for the [kernel](packages.md#kernel). `image/build.sh` copies the same files into an image.

Settings of one machine are in `/EFI/BOOT/local.cfg` on the partition, which updates leave alone. Servers have `set console=serial=3` there.

The kernel's boot arguments follow its name in `grub.cfg`. Variables there that start with `XNU.DeviceTree.` add to the device tree that GRUB gives the kernel; `%` escapes a byte. Canopy sets the UUID that the kernel waits for before mounting the root filesystem, the size of the NVRAM, and the UUID of the machine.

The menu also has the previous kernel, if an [update](packages.md#kernel) has kept one. It starts by itself if the current one cannot be loaded, but not if that one fails later. `if_attach_nx=0` turns off Skywalk, XNU's newer network layer, which nothing uses and with which received packets are not counted. `canopy_kernel` and `canopy_esp` in the boot arguments tell the running system which kernel this is and the UUID of the partition it came from. `debug=0x219` instead of `0x211` also sends the messages for debugging drivers to the serial port.

The menu has [Canopy's design](design.md) on the desktop. Its logo is where the kernel shows one next. Servers, which have their console on the serial port, get GRUB's plain menu in green.

GRUB's support for XNU dates from before kernel collections. `patches/grub/0001-boot-current-xnu.patch` brings it up to date; the patch lists its changes.

`0002-seed-from-all-bits-of-tsc.patch` corrects the random seed that GRUB gives the kernel. It was always zero on CPUs whose time stamp counter only advances in even steps, such as Intel's Alder Lake, and the kernel does not start without one.

GRUB is licensed under the GPLv3. This does not affect the kernel, which is a separate program, but images that include GRUB have to be distributed with its source, including the patch.

## Limitations

- There is no older boot loader to fall back to. If an update breaks it, the files have to be replaced from another system.
- XNU keeps track of at most 128 separate regions of memory. If the firmware reports more, it ignores the rest.
- Booting has only been tested in QEMU, with OVMF as the firmware, and with and without a display.
