# OpenZFS

`zfs.kext` is the macOS port of OpenZFS, unmodified. `kexts/openzfs/CMakeLists.txt` replaces its configure step, which expects Xcode, and takes the list of sources from its makefile.
