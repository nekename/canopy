# FreeBSD's drivers

FreeBSD's drivers are compiled unmodified and linked into kernel extensions. `upstream/freebsd` only records which commit to use; `kexts/freebsd.sh` fetches the parts that are needed.

PDFreeBSDKPI provides the kernel interfaces they call: Haiku's compatibility layer for FreeBSD network drivers, running on XNU through PureDarwin's glue. It presents one processor to drivers and calls interrupt handlers on threads.

`kexts/FreeBSDStorage` adds what storage drivers need beyond that:

- `compat/` fills in definitions that the layer lacks. FreeBSD's own headers are searched last.
- `disk.c` stands in for GEOM. Every FreeBSD disk driver publishes its disks through `disk_create`, so this is the only connection that further drivers need.
- `kernel.c` has the remaining kernel functions that they call.
- `drivers.c` lists the drivers. Those for devices on a bus that another driver provides, such as the ports of an AHCI controller, are chosen by name.
- `FreeBSDStorage.cpp` attaches drivers to PCI devices and publishes the disks as `IOBlockStorageDevice`.

Drivers can call each other's methods, as virtio's do. FreeBSD generates the functions for this from `*_if.m` files, which `kexts/freebsd.sh` does too, and `compat/sys/kobj.h` numbers the methods.

SATA disks go through CAM, FreeBSD's layer for disk protocols, which finds them after their controller has attached. CD drives are found but have no driver yet.

Tunables such as `hw.nvme.io_entries` are read from the boot arguments. Device nodes and sysctls are not provided.

The kernel collection is linked even if an extension uses a symbol that nothing defines, and calling it panics. Check for these when adding a driver.
