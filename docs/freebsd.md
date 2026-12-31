# FreeBSD's drivers

FreeBSD's drivers are compiled into kernel extensions. `upstream/freebsd` only records which commit to use, that of release 15.2; `kexts/freebsd.sh` fetches the parts that are needed and applies `patches/freebsd/sys`. The one patch there keeps USB transfers to 64 KB, as longer ones to USB 3 disks never finish in QEMU.

PDFreeBSDKPI provides the kernel interfaces they call: Haiku's compatibility layer for FreeBSD network drivers, running on XNU through PureDarwin's glue. It presents one processor to drivers and calls interrupt handlers on threads.

`kexts/FreeBSDStorage` adds what storage drivers need beyond that:

- `compat/` fills in definitions that the layer lacks, and corrects its error numbers, which are Haiku's. FreeBSD's own headers are searched last.
- `disk.c` stands in for GEOM. Every FreeBSD disk driver publishes its disks through `disk_create`, so this is the only connection that further drivers need. Each disk is opened on a thread of its own, as FreeBSD learns the size of many only then.
- `kernel.c` has the remaining kernel functions that they call.
- `drivers.c` lists the drivers. Each names the bus that its devices are on: `pci`, or another driver such as `ahci`, which provides ports.
- `FreeBSDStorage.cpp` attaches drivers to PCI devices and publishes the disks as `IOBlockStorageDevice`.

Drivers can call each other's methods, as virtio's do. FreeBSD generates the functions for this from `*_if.m` files, which `kexts/freebsd.sh` does too, with a number for each method.

SATA and SCSI disks go through CAM, FreeBSD's layer for disk protocols, which finds them after their controller has attached. So do USB disks.

USB comes with FreeBSD's whole USB stack, but only with its driver for disks. Devices can be plugged in and unplugged at any time. Unplugging a disk that is still open holds up the other devices of its controller until it is closed, as in FreeBSD. USB disks that only offer the newer UAS protocol are not supported.

## What has been tested

All in QEMU, by writing a pattern, reading it back and comparing it with the image on the host. The drivers for ahci, nvme, virtio, pvscsi, mpt, sym, xhci, ehci and uhci were tested with four CPUs, the others with one. For CD drives this includes ejecting and inserting discs, and for USB disks plugging them in and unplugging them, also while in use. CD drives, SD cards, ohci, mfi and plugging in USB disks have not been tested again since the drivers were updated from FreeBSD 14.3.

| Drivers | State |
| --- | --- |
| ahci, nvme, virtio_blk, virtio_scsi, pvscsi, mpt, sym | Work |
| xhci, ehci, uhci, with umass | Work, also for the root filesystem |
| ohci, with umass | Reads work. Larger writes are untested, as QEMU 10.0.13 stops the controller after 32 packets |
| mfi | Works until QEMU's controller stops replying after about 9 MB, and only with changes to the driver for how QEMU differs from the hardware |
| sdhci (SD cards) | Works, but only with changes to the driver for how QEMU differs from the hardware |
| aac, aacraid, ciss, mpi3mr, mpr, mps, mrsas, mvs, siis, smartpqi | Only built, as QEMU has no such hardware |

Tunables such as `hw.nvme.io_entries` are read from the boot arguments. Device nodes and sysctls are not provided.

The kernel collection is linked even if an extension uses a symbol that nothing defines, and calling it panics. Check for these when adding a driver.
