#!/bin/bash
# Builds the kernel extensions into /build/kexts and /build/kernel. Runs in the container.
set -euo pipefail

obj=/build/obj/kexts
tools=/opt/toolchain/bin
mkdir -p $obj

# The linker insists that bundles link against libSystem, though kexts take nothing from it.
$tools/clang -nostdlib -dynamiclib -install_name /usr/lib/system/libsystem_kernel.dylib \
    -x c /dev/null -o $obj/libSystem.dylib

/canopy/packages/kexts/freebsd.sh
/canopy/packages/kexts/drm.sh
for project in AppleAPIC AppleI386PCI IONetworkingFamily IOPCIFamily PureDarwin/src/Kernel/Extensions/Core/amfi \
    PureDarwin/src/Kernel/Extensions/Core/PDEventFD PureDarwin/src/Kernel/fbsdkpi PureDarwin/src/Kernel/Extensions/Graphics; do
    /canopy/patches/apply.sh $project
done
cp /canopy/packages/kexts/Graphics/PDDRMFramebuffer.cpp /build/src/fbsdkpi/xnu/

# The FreeBSD layer refers to its neighbours in PureDarwin by relative paths. Give it Canopy's instead.
extensions=/build/src/Extensions
mkdir -p $extensions/Network $extensions/Platform/IOACPIFamily/include/IOKit $extensions/Platform/IOPCIFamily
ln -sfn /build/src/IONetworkingFamily $extensions/Network/IONetworkingFamily
ln -sfn /canopy/upstream/IOACPIFamily $extensions/Platform/IOACPIFamily/include/IOKit/acpi
ln -sfn /build/src/IOPCIFamily $extensions/Platform/IOPCIFamily/include
rsync -a --delete /build/src/Graphics $extensions/

cmake -G Ninja -S /canopy/packages/kexts -B $obj -DCMAKE_SYSTEM_NAME=Darwin -DCMAKE_SYSTEM_PROCESSOR=x86_64 \
    -DCMAKE_C_COMPILER=$tools/clang -DCMAKE_CXX_COMPILER=$tools/clang++ \
    -DCMAKE_C_COMPILER_WORKS=1 -DCMAKE_CXX_COMPILER_WORKS=1 \
    -DCMAKE_AR=/usr/bin/llvm-ar -DCMAKE_RANLIB=/usr/bin/llvm-ranlib -DCMAKE_INSTALL_NAME_TOOL=$tools/install_name_tool \
    -DIIG_EXECUTABLE=$tools/iig
ninja -C $obj
rm -rf /build/kexts
cmake --install $obj --prefix /build/kexts

# No machine boots without these, so they are packaged with the kernel.
for kext in amfi AppleAPIC AppleI386PCI corecrypto IOACPIFamily IOPCIFamily PDACPIPlatform PDSPIFamily pthread; do
    rm -rf /build/kernel/System/Library/Extensions/$kext.kext
    mv /build/kexts/System/Library/Extensions/$kext.kext /build/kernel/System/Library/Extensions/
done
# The extensions keep the times at which they were linked, so this is what tells the cookbook to package them again.
touch /build/kernel
