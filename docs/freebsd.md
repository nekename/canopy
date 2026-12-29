# FreeBSD's drivers

FreeBSD's drivers are compiled unmodified and linked into kernel extensions. `upstream/freebsd` only records which commit to use; `kexts/freebsd.sh` fetches the parts that are needed.

PDFreeBSDKPI provides the kernel interfaces they call: Haiku's compatibility layer for FreeBSD network drivers, running on XNU through PureDarwin's glue. It presents one processor to drivers and calls interrupt handlers on threads.

The kernel collection is linked even if an extension uses a symbol that nothing defines, and calling it panics. Check for these when adding a driver.
