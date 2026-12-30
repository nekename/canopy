# dyld and libSystem

dyld loads programs and their libraries. libSystem is the C library and everything else that every program links with. `libsystem/build.sh` builds both from Apple's sources into `/build/libsystem`, which becomes the root filesystem.

Until there is an init system, `libsystem/launchd.c` takes its place. It checks that threads, processes and dispatch queues work, prints the result, and waits.

## How it is built

- **Headers:** `headers.sh` assembles an SDK in `/build/obj/libsystem/sdk`. Most headers come from the projects themselves. For those that Apple does not publish there are stand-ins, from PureDarwin where it has them, otherwise from `libsystem/include`.
- **Xcode projects:** xcbuild builds most of Apple's libraries from their own projects (see [toolchain.md](toolchain.md)).
- **CMake:** `CMakeLists.txt` covers the parts without a usable project.
- **LLVM:** `llvm.sh` builds the C++ library, the unwinder and the compiler's runtime. The submodule only records the commit; the script fetches the parts it needs.
- **Linking:** The libraries depend on each other in circles, so they are linked twice. In the first round `libsystem/ld` ignores missing symbols. The second links against the results of the first, and fails if anything is missing.

## Replacements for closed parts

| Part | Source |
| --- | --- |
| libxpc, libsystem_trace, libsystem_sandbox, CrashReporterClient | PureDarwin |
| corecrypto | See [corecrypto.md](corecrypto.md) |
| libm | openlibm, with additions from PureDarwin |
| libmacho | cctools-port |
| Hooks for starting and forking a process | `libsystem/hooks.c`, which does nothing |

## Patches

| Project | Purpose |
| --- | --- |
| CommonCrypto | Leave out SHA-3, which corecrypto lacks |
| copyfile | Build without libquarantine |
| dyld | Build with clang 19 |
| Libc, libpthread | Declare a variable from an unpublished header; leave out Libc's fast path for APFS |
| libdispatch | Build without work intervals, which the kernel only has on Arm |
| Libinfo | Build with the published DNS-SD header and on Linux |
| libmalloc | Define the variants of the nano allocator |
| Libnotify | Use the public SDK |
| libplatform | Define `ffs`, `ffsl`, `fls` and `flsl` |
| Libsystem | Leave out libcache and libsystem_coreservices, which are closed source |
| libsystem_trace | Follow macOS 26's interface, and do not load CoreFoundation when a process starts |
| llvm | Export the compiler's runtime |
| removefile | Build without purgeable files, a feature of APFS |
| xnu (0008) | Build libsyscall without the USB family's error messages |

## Limitations

- There is no Objective-C runtime. Blocks, dispatch objects and XPC objects are not Objective-C objects.
- CommonCrypto has no public-key cryptography, big numbers or SHA-3.
- There is no shared cache, so dyld loads each library from its own file.
- DTrace probes are disabled.
- Nothing provides the services that some functions ask for: launchd, notifyd, syslogd, opendirectoryd, configd and mDNSResponder.
- libsystem_sandbox can compile profiles, but nothing enforces them.

Only the checks in `launchd.c` have been run, in QEMU.
