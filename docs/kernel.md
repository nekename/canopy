# Kernel

Canopy builds XNU 12377.121.6 (Darwin 25.5, macOS 26.5) in its `RELEASE X86_64` configuration. `packages/kernel/build.sh` applies `patches/xnu` to a copy of the source, so the submodule stays untouched.

## Patches

| Patch | Purpose |
| --- | --- |
| 0001 | Let the build validate export lists on Linux, where `/dev/null` cannot be seeked |
| 0002 | Boot without typed allocation data, which only Apple's compiler generates (from [darwin_embedded](https://github.com/merckhung/darwin_embedded)) |
| 0003 | Use the clock frequency measured by the boot loader when the CPU does not report its own, and in virtual machines, which may make it up |
| 0004 | Accept Intel CPUs that Apple never shipped |
| 0005 | Build Apple's NVRAM controller class for x86_64 too, which the platform driver needs (from PureDarwin) |
| 0006 | Boot without Apple's closed-source trust cache verifier (from PureDarwin; see [code signing](code-signing.md)) |
| 0007 | Start more than one CPU, including in several sockets (partly from PureDarwin) |
| 0008 | Build libsyscall, the user side of system calls, without the USB family (see [libsystem.md](libsystem.md)) |
| 0009 | Pass on non-ASCII characters typed and printed on the console |
| 0010 | Identify users and groups in the kernel, as on iOS, instead of waiting for macOS's opendirectoryd |
| 0011 | Let graphics drivers share memory and files with programs: `mmap` of character devices, and file descriptors for buffers and fences, and `F_PD_SAMEFILE` to compare what two descriptors refer to (from PureDarwin) |
| 0012 | Map the memory of devices above 16 TiB, where firmware may put that of graphics cards (from PureDarwin) |
| 0013 | Report one device number for a node in `/dev` whose files each have their own, as those of graphics cards and input devices do |
| 0014 | Show [Canopy's logo](design.md) and XNU's progress bar over the messages on the console while starting. The init system [takes over](init.md) through `kern.progressmeter` (up to 1024) and `kern.progressmeterenable` |
| 0015 | Leave out messages that say nothing is wrong |
| 0016 | Do not wait 30 seconds for NVRAM, which the boot loader does not provide |
| 0017 | Let programs set the base address of the FS segment, which [those for Linux](linux.md) need (from PureDarwin) |
| 0018 | Wait for input on `/dev/console` with `poll` and kqueue, not only with `select` |
| 0019 | Keep sockets that wait in the queue of another socket, instead of dropping their data as garbage once the sender has closed them (from PureDarwin) |
| 0020 | Let drivers of character devices return a value from `ioctl`, as FreeBSD's input drivers do |

## Differences from Apple's kernel

- **Weaker heap hardening.** Debian's clang cannot tell which types contain pointers, so `packages/kernel/apple-builtins.h` reports every type as plain data. Allocation works normally, but XNU no longer keeps pointers and data in separate heaps.
- **Stand-in headers.** XNU includes headers from the closed-source TrustCache, CodeSignature and CoreEntitlements projects. `packages/kernel/include` has PureDarwin's reconstructions, which are only valid for x86_64.
- **No profiling of extensions.** `packages/kernel/cc_kext.c` stubs out the hooks for it.

## CPU support

Intel CPUs that XNU does not recognise are treated as Ice Lake if they have AVX2, and rejected otherwise. Newer Atom-class chips without AVX2 and all AMD CPUs are therefore unsupported. PureDarwin's XNU has AMD support that could be ported.

Booting has only been tested in QEMU, with models from Penryn to Sapphire Rapids and up to 8 CPUs in 4 sockets. QEMU's default Haswell reports a pre-release stepping that XNU rejects; use `-cpu Haswell-noTSX,stepping=3`.
