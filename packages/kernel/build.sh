#!/bin/bash
# Builds the XNU kernel. Runs in the container; the result goes to /build/kernel.
set -euo pipefail

root=/canopy
src=/build/src
obj=/build/obj
export CANOPY_SDK=/build/sdk

$root/patches/apply.sh xnu
$root/patches/apply.sh libdispatch

cmake -G Ninja -S $root/upstream/AvailabilityVersions -B $obj/AvailabilityVersions \
    -DSRCROOT=$root/upstream/AvailabilityVersions -DOBJROOT=$obj/AvailabilityVersions \
    -DDSTROOT=$CANOPY_SDK -DAV_VERSION=157.2 -DINSTALL_KERNEL_HEADERS=1
ninja -C $obj/AvailabilityVersions install

# The logo that the console shows while the system starts, as how much of each pixel it leaves empty
logo=$obj/boot-logo
mkdir -p $logo
{
    echo '#define kBootLogoSize 160'
    for scale in 1 2; do
        echo "static const unsigned char boot_logo${scale}x[] = {"
        rsvg-convert -w $((160 * scale)) $root/branding/leaf-white.svg | pngtopnm -alpha | pnminvert |
            tail -c $((160 * scale * 160 * scale)) | xxd -i
        echo '};'
    done
} > $logo/new
cmp -s $logo/new $logo/boot_logo_data.h || cp $logo/new $logo/boot_logo_data.h

kernel_make() {
    make --output-sync=target -C $src/xnu "$@" \
        SDKROOT=macosx TARGET_CONFIGS="RELEASE X86_64 NONE" \
        OBJROOT=$obj/xnu DSTROOT=/build/dst SYMROOT=/build/sym \
        HOST_CC=/opt/toolchain/bin/host-cc HOST_CODESIGN=true \
        RC_DARWIN_KERNEL_VERSION=25.5.0 \
        OTHER_CFLAGS="-include $root/packages/kernel/apple-builtins.h -I$obj/boot-logo \
            -mllvm -disable-atexit-based-global-dtor-lowering" \
        LD_KERNEL_LIBS=-lcanopy_cc_kext \
        BUILD_LTO=0 BUILD_WERROR=0 BUILD_DSYM=0 DO_CTFMERGE=0
}

# Headers that XNU expects from other Apple projects: ours for the closed ones, libdispatch's for
# firehose, with the same definitions resolved as in libfirehose_kernel.xcconfig.
sdk_include=$CANOPY_SDK/usr/local/include/kernel
mkdir -p $sdk_include/os $CANOPY_SDK/usr/local/lib/kernel
cp -R $root/packages/kernel/include/*/ $sdk_include/
unifdef -x2 -DKERNEL=1 -DOS_FIREHOSE_SPI=1 -DOS_VOUCHER_ACTIVITY_SPI_TYPES=1 -UOS_VOUCHER_ACTIVITY_SPI \
    -o $sdk_include/os/firehose_buffer_private.h $src/libdispatch/os/firehose_buffer_private.h

# Exports headers for the kernel itself and installs the ones that extensions use into /build/dst.
kernel_make installhdrs

# libfirehose_kernel, the logging buffer shared between the kernel and libdispatch.
xcrun clang -mkernel -nostdlibinc -std=gnu17 -O2 -w \
    -DKERNEL=1 -DKERNEL_PRIVATE=1 -DXNU_KERNEL_PRIVATE=1 -DDISPATCH_USE_DTRACE=0 \
    -DOS_ATOMIC_CONFIG_MEMORY_ORDER_DEPENDENCY=1 -DOS_ATOMIC_CONFIG_STARVATION_FREE_ONLY=0 \
    -I$src/libdispatch -I$obj/xnu/EXPORT_HDRS/{libkern/firehose,osfmk,bsd,libkern,pexpert} \
    -I$src/xnu/{osfmk,bsd,libkern,EXTERNAL_HEADERS} -I$sdk_include \
    -c $src/libdispatch/src/firehose/firehose_buffer.c -o $obj/firehose_buffer.o
xcrun libtool -static -o $CANOPY_SDK/usr/local/lib/kernel/libfirehose_kernel.a $obj/firehose_buffer.o

xcrun clang -mkernel -nostdlibinc -O2 -w -c $root/packages/kernel/cc_kext.c -o $obj/cc_kext.o
xcrun libtool -static -o $CANOPY_SDK/usr/local/lib/kernel/libcanopy_cc_kext.a $obj/cc_kext.o

kernel_make all

# What the kernel package contains. System.kext describes the kernel's interfaces to extensions.
rm -rf /build/kernel
mkdir -p /build/kernel/System/Library/{Extensions,Kernels} /build/kernel/usr/libexec
cp -p $obj/xnu/RELEASE_X86_64/kernel /build/kernel/System/Library/Kernels/
cp -a $obj/xnu/RELEASE_X86_64/config/System.kext /build/kernel/System/Library/Extensions/
cp -p $root/packages/kernel/link-kernel /build/kernel/usr/libexec/
