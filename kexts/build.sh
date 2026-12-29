#!/bin/bash
# Builds the kernel extensions into /build/kexts. Runs in the container.
set -euo pipefail

obj=/build/obj/kexts
tools=/opt/toolchain/bin
mkdir -p $obj

# The linker insists that bundles link against libSystem, though kexts take nothing from it.
$tools/clang -nostdlib -dynamiclib -install_name /usr/lib/system/libsystem_kernel.dylib \
    -x c /dev/null -o $obj/libSystem.dylib

/canopy/kexts/freebsd.sh
for project in AppleAPIC AppleI386PCI IONetworkingFamily IOPCIFamily; do
    /canopy/patches/apply.sh $project
done

cmake -G Ninja -S /canopy/kexts -B $obj -DCMAKE_SYSTEM_NAME=Darwin -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
    -DCMAKE_C_COMPILER=$tools/clang -DCMAKE_CXX_COMPILER=$tools/clang++ \
    -DCMAKE_C_COMPILER_WORKS=1 -DCMAKE_CXX_COMPILER_WORKS=1 \
    -DCMAKE_AR=/usr/bin/llvm-ar -DCMAKE_RANLIB=/usr/bin/llvm-ranlib -DCMAKE_INSTALL_NAME_TOOL=$tools/install_name_tool \
    -DIIG_EXECUTABLE=$tools/iig
ninja -C $obj
rm -rf /build/kexts
cmake --install $obj --prefix /build/kexts
