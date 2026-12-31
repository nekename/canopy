# OpenZFS

The root filesystem is a ZFS pool. `zfs.kext` is the macOS port of OpenZFS, unmodified. `packages/kexts/openzfs/CMakeLists.txt` replaces its configure step, which expects Xcode, and takes the list of sources from its makefile.

- **Creating the pool:** `boot/build.sh` writes it from the directory `/build/root` with FreeBSD's `makefs`, which needs no ZFS support from the kernel of the build host. `boot/makefs.sh` builds `makefs`, fetching only the parts of FreeBSD that it needs.
- **Finding it:** the boot argument `zfs_boot=canopy` in `boot/grub.cfg` names the pool. OpenZFS imports it from any disk or ZFS partition that XNU finds and offers its `bootfs` dataset as the root device.

Every image has the same pool GUID, so two of them cannot be imported at once.
