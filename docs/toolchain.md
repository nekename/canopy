# Toolchain

XNU's makefiles expect macOS and Xcode. The container (`container/Containerfile`) provides what they need on Linux instead:

- **Compiler:** Debian's clang, targeting `x86_64-apple-macos26.5`, with the linker and Mach-O tools from cctools-port.
- **Apple build tools:** `migcom` is built from Apple's bootstrap_cmds. `iig` is closed source, so PureDarwin's iig-tools stands in for it.
- **Xcode projects:** Facebook's xcbuild stands in for `xcodebuild`. `container/xcode` describes the platform, architectures and product types that it expects from Xcode, as well as the rules for MIG and DTrace.
- **Rust:** rustup installs a pinned release with the standard library for `x86_64-apple-darwin`, as Debian's is too old for uutils. Mesa and COSMIC need newer versions of cbindgen and just than Debian's as well, and fontconfig of Meson, which comes from PyPI. Programs link with the same clang and SDK as everything else.
- **Shims:** `container/shims` holds small replacements for `xcrun`, `plutil`, `sw_vers` and similar, installed at their macOS paths so that the makefiles need no patches.

There is no macOS SDK. `packages/kernel/build.sh` assembles a small one for the kernel from AvailabilityVersions and the headers in `packages/kernel/include`, and `packages/libsystem/headers.sh` one for everything else.

The Apple sources are all pinned to the macOS 26.5 release (tag `macos-265` in Apple's [distribution-macOS](https://github.com/apple-oss-distributions/distribution-macOS)). Update them together.

## iig-tools patches

| Patch | Purpose |
| --- | --- |
| 0001 | Accept array bounds given as macros, which XNU's interfaces use |
| 0002 | Generate kernel-side dispatch in the form this XNU version expects |
| 0003 | Pass pointers to a file's own enums and structs by value, as IOPCIFamily and IOStorageFamily need |

The first two come from [darwin_embedded](https://github.com/merckhung/darwin_embedded).

## xcbuild patches

xcbuild is no longer maintained and knows the projects of 2017.

| Patch | Purpose |
| --- | --- |
| 0001 | Build with current compilers |
| 0002 | Add what Apple's current projects need; the patch lists its changes |
