# Kernel extensions

XNU contains no hardware drivers. Everything beyond the CPU comes from extensions, which `kexts/build.sh` builds and `boot/build.sh` links into the kernel collection.

| Extension | Purpose | Source |
| --- | --- | --- |
| corecrypto | Cryptography and random numbers ([not secure](corecrypto.md)) | PureDarwin's corecrypto fork |
| amfi | Stand-in for Apple's code-signing policy ([enforces nothing](code-signing.md)) | PureDarwin |

They are built with PureDarwin's CMake functions.
