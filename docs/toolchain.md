# Toolchain

XNU's makefiles expect macOS and Xcode. The container (`container/Containerfile`) provides what they need on Linux instead:

- **Compiler:** Debian's clang, targeting `x86_64-apple-macos26.5`, with the linker and Mach-O tools from cctools-port.
- **Apple build tools:** `migcom` is built from Apple's bootstrap_cmds. `iig` is closed source, so PureDarwin's iig-tools stands in for it.
- **Kernel collections:** PureDarwin's kc-tools links the kernel and its extensions into the single file that XNU boots from.
- **Shims:** `container/shims` holds small replacements for `xcrun`, `plutil`, `sw_vers` and similar, installed at their macOS paths so that the makefiles need no patches.

There is no macOS SDK. `kernel/build.sh` assembles a small one from AvailabilityVersions and the headers in `kernel/include`.

The Apple sources are all pinned to the macOS 26.5 release (tag `macos-265` in Apple's [distribution-macOS](https://github.com/apple-oss-distributions/distribution-macOS)). Update them together.

## iig-tools patches

| Patch | Purpose |
| --- | --- |
| 0001 | Accept array bounds given as macros, which XNU's interfaces use |
| 0002 | Generate kernel-side dispatch in the form this XNU version expects |
| 0003 | Pass pointers to a file's own enums and structs by value, as IOPCIFamily and IOStorageFamily need |

The first two come from [darwin_embedded](https://github.com/merckhung/darwin_embedded).
