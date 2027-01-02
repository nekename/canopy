# dyld and libSystem

dyld loads programs and their libraries. libSystem is the C library and everything else that every program links with. `packages/libsystem/build.sh` builds both, and the Objective-C runtime, from Apple's sources into `/build/libsystem`, which becomes the root filesystem.

## How it is built

- **Headers:** `headers.sh` assembles an SDK in `/build/obj/libsystem/sdk`. Most headers come from the projects themselves. For those that Apple does not publish there are stand-ins, from PureDarwin where it has them, otherwise from `packages/libsystem/include`.
- **Xcode projects:** xcbuild builds most of Apple's libraries from their own projects (see [toolchain.md](toolchain.md)).
- **CMake:** `CMakeLists.txt` covers the parts without a usable project.
- **LLVM:** `llvm.sh` builds the C++ library, the unwinder and the compiler's runtime. dyld includes the C++ library; other programs use it as `libc++.1.dylib`. It exports only the symbols that LLVM lists as weak as such, as dyld would otherwise mix it up with the copy that some programs bring along, and they crash.
- **Locales:** `locales.sh` compiles FreeBSD's definitions, which come from Unicode's CLDR, with `localedef` from Apple's adv_cmds. Apple no longer publishes its own. The two systems use the same format for the categories that are plain text.
- **Linking:** The libraries depend on each other in circles, so they are linked twice. In the first round `packages/libsystem/ld` ignores missing symbols. The second links against the results of the first, and fails if anything is missing.
- **Objective-C:** libdispatch, libxpc and Blocks use libobjc, which itself uses libSystem, so it takes part in both rounds. As on macOS, they link it upward, so that its initializers run after theirs. The linker places each class of libdispatch right before the functions of that kind of object, which libdispatch relies on.

## Replacements for closed parts

| Part | Source |
| --- | --- |
| libxpc, libsystem_trace, libsystem_sandbox, CrashReporterClient | PureDarwin |
| corecrypto | See [corecrypto.md](corecrypto.md) |
| libm | openlibm, with additions from PureDarwin and `packages/libsystem/math.c` |
| libmacho | cctools-port |
| libsystem_coreservices | `packages/libsystem/coreservices.c` |
| Hooks for starting and forking a process, and the process that is responsible for another | `packages/libsystem/hooks.c`, which does nothing |

## Patches

| Project | Purpose |
| --- | --- |
| CommonCrypto | Leave out SHA-3, which corecrypto lacks |
| copyfile | Build without libquarantine |
| dyld | Build with clang 19, and start programs with weak symbols although the C++ library lacks the newest variants of `operator new` |
| Libc, libpthread | Declare a variable from an unpublished header; leave out Libc's fast path for APFS; accept passwords hashed with SHA-512 (from PureDarwin); count monotonic time from the same moment as the kernel |
| libdispatch | Build without work intervals, which the kernel only has on Arm |
| Libinfo | Build with the published DNS-SD header and on Linux; export `getifmaddrs`; check group membership without Open Directory |
| libmalloc | Define the variants of the nano allocator |
| Libnotify | Use the public SDK |
| libplatform | Define `ffs`, `ffsl`, `fls` and `flsl` |
| Libsystem | Leave out libcache, which is closed source |
| libsystem_trace | Follow macOS 26's interface, and do not load CoreFoundation when a process starts |
| libxpc | Report that a process holds no entitlements of its own, as Libnotify aborts if it holds all of them |
| llvm | Export the compiler's runtime |
| objc4 | Build with clang 19, without DTrace and Rosetta, and look for Swift's runtime by name |
| removefile | Build without purgeable files, a feature of APFS |
| xnu (0008) | Build libsyscall without the USB family's error messages |

## Limitations

- As on macOS, sending `copy` to a block needs CoreFoundation. `Block_copy` works without it.
- Compared with macOS, libm lacks the variants for `#pragma STDC FENV_ACCESS`, half precision and the geometric functions of `<simd/simd.h>`. Most functions that no public header declares are missing throughout libSystem.
- CommonCrypto has no public-key cryptography, big numbers or SHA-3.
- There is no shared cache, so dyld loads each library from its own file, and the kernel logs two messages about it for every program that starts, unless `vm.shared_region_trace_level` is 0, which the init system sets.
- Users have no directories of their own for temporary and cached files, as nothing creates them. Programs that ask for one get the shared directory for temporary files.
- DTrace probes are disabled.
- Nothing provides the services that some functions ask for: the bootstrap server (see [init.md](init.md)), notifyd, syslogd, opendirectoryd and configd.
- libsystem_sandbox can compile profiles, but nothing enforces them.

The init system, [CoreFoundation](corefoundation.md) and the [shell and utilities](userland.md) run on it in QEMU, as do tests of Objective-C classes, exceptions, blocks, dispatch queues and XPC objects, and of libm's additions. So do unmodified macOS builds of ripgrep, fzf, jq, tmux, SQLite, bc, pbzip2, dialog and cmatrix. Of the locales, `en_US.UTF-8` and `de_DE.UTF-8` have been tried.
