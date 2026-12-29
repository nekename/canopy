#!/bin/bash
# Builds out/boot.img, a disk with the loader and the kernel on an EFI system partition, and the root filesystem
# in a ZFS pool. Runs in the container.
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

# XNU only boots from a kernel collection. The codeless kexts are the kernel interfaces others depend on.
# kc-builder binds each extension to the ones before it.
kexts=()
for kext in $($root/boot/kext-order.py /build/kexts/System/Library/Extensions); do kexts+=(-kext "$kext"); done
for kext in /build/obj/xnu/RELEASE_X86_64/config/System.kext/PlugIns/*.kext; do kexts+=(-codeless "$kext"); done
/opt/toolchain/bin/kc-builder -kernel $root/out/kernel "${kexts[@]}" -o $obj/kernel.kc

efi=$obj/efi.img
rm -f $efi
truncate -s 64M $efi
mkfs.vfat -F 32 $efi > /dev/null
mmd -i $efi ::EFI ::EFI/BOOT
mcopy -i $efi $obj/xnu-loader.efi ::EFI/BOOT/BOOTX64.EFI
mcopy -i $efi $obj/kernel.kc ::EFI/BOOT/kernel
mcopy -i $efi $root/boot/boot-args.txt ::EFI/BOOT/boot-args.txt

# OpenZFS imports the pool that boot-args.txt names.
$root/boot/makefs.sh
rm -rf /build/root
mkdir -p /build/root/dev
/build/makefs/makefs -t zfs -s 256m -o poolname=canopy -o rootpath=/ -o bootfs=canopy $obj/root.img /build/root

rm -f $image
truncate -s 322M $image
sfdisk -q $image <<EOF
label: gpt
start=1MiB, size=64MiB, type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B, name=EFI
size=256MiB, type=6A898CC3-1DD2-11B2-99A6-080020736631, name=ZFS
EOF
dd if=$efi of=$image bs=1M seek=1 conv=notrunc,sparse status=none
dd if=$obj/root.img of=$image bs=1M seek=65 conv=notrunc,sparse status=none
