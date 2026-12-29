# Kernel extensions

XNU contains no hardware drivers. Everything beyond the CPU comes from extensions, which `kexts/build.sh` builds and `boot/build.sh` links into the kernel collection.

| Extension | Purpose | Source |
| --- | --- | --- |
| corecrypto | Cryptography and random numbers ([not secure](corecrypto.md)) | PureDarwin's corecrypto fork |
| amfi | Stand-in for Apple's code-signing policy ([enforces nothing](code-signing.md)) | PureDarwin |
| pthread | Kernel side of threads and work queues | Apple |
| IOACPIFamily | Base classes for ACPI devices | Apple |
| PDACPIPlatform | Platform driver: finds CPUs and devices through ACPI, handles power and NVRAM | PureDarwin, built on [uACPI](https://github.com/uACPI/uACPI) |
| PDSPIFamily | SPI bus support, whose headers PDACPIPlatform uses | PureDarwin |
| AppleAPIC | Interrupt controllers | Apple |

They are built with PureDarwin's CMake functions. Apple's are from the macOS 26.5 release, except for IOACPIFamily and AppleAPIC, which it has not published for years.

## Patches

| Project | Changes |
| --- | --- |
| AppleAPIC | Connection to the CPU's interrupt controller, which Apple's closed platform driver makes on macOS, and locking around register access (both from PureDarwin) |
