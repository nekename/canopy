# OpenZFS

The root filesystem is a ZFS pool. `zfs.kext` is the macOS port of OpenZFS, with one patch: a pool without block cloning, such as the one that `makefs` creates, refuses to clone files with the error of macOS, after which programs copy them. `packages/kexts/openzfs/CMakeLists.txt` replaces its configure step, which expects Xcode, and takes the list of sources from its makefile.

- **Creating the pool:** `image/build.sh` writes it from the directory `/build/root` with FreeBSD's `makefs`, which needs no ZFS support from the kernel of the build host. `image/makefs.sh` builds `makefs`, fetching only the parts of FreeBSD that it needs.
- **Finding it:** the boot argument `zfs_boot=canopy` in `packages/bootloader/grub.cfg` names the pool. OpenZFS imports it from any disk or ZFS partition that XNU finds and offers its `bootfs` dataset as the root device.

The package `zfs` has the tools: `zpool`, `zfs` and `zdb`. `zpool` does not recognise virtual disks, as there is no DiskArbitration. Listing the pool and its datasets, and creating and removing a snapshot, have been tested.

Every image has the same pool GUID, so two of them cannot be imported at once.
