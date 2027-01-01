# CoreFoundation and Foundation

CoreFoundation provides strings, collections, property lists, run loops, locales and time zones to programs for macOS, and to Rust's crates when they build for it. Foundation provides the same and more, such as files, processes, networking and JSON, as Objective-C classes. They and what they need are [packages](packages.md), with their recipes in `packages/recipes/libs`.

| Part | Source |
| --- | --- |
| CoreFoundation | Apple's [swift-corelibs-foundation](https://github.com/swiftlang/swift-corelibs-foundation), as the separate release of CoreFoundation ended in 2015 |
| `CFNotificationCenter`, `CFFileDescriptor`, `CFStringTokenizer`, XML trees and the classes of its objects | PureDarwin, as Apple does not publish them |
| Foundation | PureDarwin, as Apple does not publish its own |
| libicucore | Apple's ICU. The recipe follows the settings of its makefile, which only runs on macOS. A copy for the build machine builds the data |
| libiconv, `iconv` | Apple's libiconv, built with xcbuild. The tables of its encodings come prebuilt |
| Time zones | The [tz database](https://github.com/eggert/tz), in `/var/db/timezone` as on macOS, from the `tzdata` package. `/etc/localtime` selects the system's, which is UTC |

CoreFoundation is built with its own runtime rather than Swift's, so that objects are laid out as on macOS, where the compiler creates constant strings in that form. The linker is told to run `__CFInitialize` when the library is loaded, which nothing in the source does on Apple's systems.

The two share their objects: a `CFArray` is also an `NSArray`. Each therefore needs the other, so one recipe builds both. CoreFoundation is linked with a stand-in that only has the names of Foundation's classes, and exports them as on macOS. `classes.m` has what PureDarwin does differently from Apple, which is mainly that blocks can be sent `copy`.

## Patches

| Project | Purpose |
| --- | --- |
| ICU | Do not include an unpublished header |
| swift-corelibs-foundation (0001) | Build as a system library without Swift |
| swift-corelibs-foundation (0002) | Restore Mach ports, message ports and user notifications from an earlier release |
| swift-corelibs-foundation (0003) | Share objects with Objective-C, and export more of what macOS does (from PureDarwin, whose copy is of an older release) |

## Limitations

- Foundation is a reimplementation, so programs can need classes or methods that it lacks. It names them when that happens.
- Programs written in Swift also need Swift's own libraries, which are not included.
- Message ports with a name need the bootstrap server, notifications between processes notifyd, and user notifications a program that shows them. None of them exists yet.
- Preferences are read and written directly, as there is no cfprefsd.
- `gethostuuid` fails, as PureDarwin's platform driver publishes the machine's UUID on another device than XNU reads it from. Programs that read preferences for the machine therefore print a warning, and get none.

Property lists, dates, run loops with Mach ports and encodings have been tested in QEMU, and the desktop uses CoreFoundation. Of Foundation, strings, collections, JSON, property lists, archives, URLs, files, exceptions, timers, notifications, operation queues, dates, regular expressions, predicates, processes and preferences have. An unmodified macOS build of Python runs, including its compiled modules. Nothing else has been tested.
