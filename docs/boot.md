# Boot loader

GRUB loads the kernel collection from the EFI system partition with its `xnu_kernel64` command. `boot/grub.sh` builds it, `boot/grub.cfg` configures it, and `boot/build.sh` puts it in the image. Only UEFI on x86_64 is supported.

The kernel's boot arguments follow its name in `grub.cfg`. Variables there that start with `XNU.DeviceTree.` add to the device tree that GRUB gives the kernel; `%` escapes a byte. Canopy sets the UUID that the kernel waits for before mounting the root filesystem, the size of the NVRAM, and the UUID of the machine.

GRUB's support for XNU dates from before kernel collections. `patches/grub/0001-boot-current-xnu.patch` brings it up to date; the patch lists its changes.

GRUB is licensed under the GPLv3. This does not affect the kernel, which is a separate program, but images that include GRUB have to be distributed with its source, including the patch.

## Limitations

- XNU keeps track of at most 128 separate regions of memory. If the firmware reports more, it ignores the rest.
- Booting has only been tested in QEMU, with OVMF as the firmware, and with and without a display.
