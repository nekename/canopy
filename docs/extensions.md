# Kernel extensions

XNU contains no hardware drivers. Everything beyond the CPU comes from extensions, which `kexts/build.sh` builds and `boot/build.sh` links into the kernel collection.

| Extension | Purpose | Source |
| --- | --- | --- |
| corecrypto | Cryptography and random numbers ([not secure](corecrypto.md)) | PureDarwin's corecrypto fork |
| amfi | Stand-in for Apple's code-signing policy ([enforces nothing](code-signing.md)) | PureDarwin |
| pthread | Kernel side of threads and work queues | Apple |

They are built with PureDarwin's CMake functions. Apple's are from the macOS 26.5 release.
