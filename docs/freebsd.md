# FreeBSD's drivers

FreeBSD's drivers are compiled unmodified and linked into kernel extensions. `upstream/freebsd` only records which commit to use; `kexts/freebsd.sh` fetches the parts that are needed.

PDFreeBSDKPI provides the kernel interfaces they call: Haiku's compatibility layer for FreeBSD network drivers, running on XNU through PureDarwin's glue. It presents one processor to drivers and calls interrupt handlers on threads.

`kexts/FreeBSDStorage` adds what storage drivers need beyond that:

- `compat/` fills in definitions that the layer lacks. FreeBSD's own headers are searched last.
- `disk.c` stands in for GEOM. Every FreeBSD disk driver publishes its disks through `disk_create`, so this is the only connection that further drivers need.
- `FreeBSDStorage.cpp` attaches drivers to PCI devices and publishes the disks as `IOBlockStorageDevice`.

Tunables such as `hw.nvme.io_entries` are read from the boot arguments. Device nodes and sysctls are not provided.

The kernel collection is linked even if an extension uses a symbol that nothing defines, and calling it panics. Check for these when adding a driver.
