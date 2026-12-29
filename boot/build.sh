#!/bin/bash
# Builds out/boot.img, a UEFI-bootable FAT image with the loader and the kernel. Runs in the container.
set -euo pipefail

root=/canopy
obj=/build/obj/xnu-loader
image=$root/out/boot.img

$root/patches/apply.sh xnu-loader
cmake -G Ninja -S /build/src/xnu-loader -B $obj -DARCH=x86_64 -DGNU_EFI_DIR=/usr \
    -DCMAKE_SYSTEM_NAME=Generic -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_C_COMPILER=x86_64-linux-gnu-gcc -DCMAKE_ASM_COMPILER=x86_64-linux-gnu-gcc \
    -DCMAKE_LINKER=/usr/bin/x86_64-linux-gnu-ld -DCMAKE_OBJCOPY=/usr/bin/x86_64-linux-gnu-objcopy
ninja -C $obj

# XNU only boots from a kernel collection.
/opt/toolchain/bin/kc-builder -kernel $root/out/kernel -o $obj/kernel.kc

rm -f $image
truncate -s 64M $image
mkfs.vfat -F 32 $image > /dev/null
mmd -i $image ::EFI ::EFI/BOOT
mcopy -i $image $obj/xnu-loader.efi ::EFI/BOOT/BOOTX64.EFI
mcopy -i $image $obj/kernel.kc ::EFI/BOOT/kernel
mcopy -i $image $root/boot/boot-args.txt ::EFI/BOOT/boot-args.txt
