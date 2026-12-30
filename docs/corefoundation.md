# CoreFoundation

CoreFoundation provides strings, collections, property lists, run loops, locales and time zones to programs for macOS, and to Rust's crates when they build for it. `corefoundation/build.sh` builds it and what it needs into `/build/corefoundation`, which becomes part of the root filesystem, and adds the headers and libraries to the SDK (see [libsystem.md](libsystem.md)).

| Part | Source |
| --- | --- |
| CoreFoundation | Apple's [swift-corelibs-foundation](https://github.com/swiftlang/swift-corelibs-foundation), as the separate release of CoreFoundation ended in 2015 |
| `CFNotificationCenter` | PureDarwin, as Apple does not publish it |
| libicucore | Apple's ICU. `icu.sh` follows the settings of its makefile, which only runs on macOS. A copy for the build machine builds the data |
| libiconv, `iconv` | Apple's libiconv, built with xcbuild. The tables of its encodings come prebuilt |
| Time zones | The [tz database](https://github.com/eggert/tz), in `/var/db/timezone` as on macOS. `/etc/localtime` selects the system's, which is UTC |

CoreFoundation is built with its own runtime rather than Swift's, so that objects are laid out as on macOS, where the compiler creates constant strings in that form. The linker is told to run `__CFInitialize` when the library is loaded, which nothing in the source does on Apple's systems.

## Patches

| Project | Purpose |
| --- | --- |
| ICU | Do not include an unpublished header |
| swift-corelibs-foundation (0001) | Build as a system library without Swift |
| swift-corelibs-foundation (0002) | Restore Mach ports, message ports and user notifications from an earlier release |

## Limitations

- There is no Objective-C runtime, so objects are not bridged to those of Foundation.
- Message ports with a name need the bootstrap server, notifications between processes notifyd, and user notifications a program that shows them. None of them exists yet.
- Preferences are read and written directly, as there is no cfprefsd.

`init/check-corefoundation.c` checks property lists, dates, run loops with Mach ports and encodings at every boot. Nothing else has been tested.
