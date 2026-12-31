#!/bin/bash
# Builds out/boot.img, a disk with the loader and the kernel on an EFI system partition, and the root filesystem
# in a ZFS pool: build.sh [desktop], where desktop makes out/desktop.img instead. Runs in the container.
set -euo pipefail

root=/canopy
obj=/build/obj/boot
config=${1:-canopy}
image=$root/out/${1:-boot}.img
# The size of the root filesystem in GiB
size=$([ $config = desktop ] && echo 6 || echo 1)
mkdir -p $obj

$root/boot/grub.sh

# Redox's installer creates the root filesystem from the packages, and adds a copy of its configuration.
rm -rf /build/root
mkdir /build/root
TARGET=x86_64-apple-darwin /build/obj/cookbook/release/redox_installer --config=$root/packages/$config.toml \
    --cookbook=/build/cookbook /build/root > $obj/installer.log || { tail -n 30 $obj/installer.log; exit 1; }
rm /build/root/filesystem.toml

# Link the kernel with the extensions in the image, as Canopy itself does after an update.
PATH=$(echo /build/cookbook/recipes/kernel/kc-tools/target/*-linux-gnu/stage/usr/bin):$PATH \
    /build/root/usr/libexec/link-kernel /build/root $obj/kernel.kc

# Updating the kernel needs room for three kernel collections.
efi=$obj/efi.img
rm -f $efi
truncate -s 512M $efi
mkfs.vfat -F 32 $efi > /dev/null
mmd -i $efi ::EFI ::EFI/BOOT
/build/grub/bin/grub-mkimage -O x86_64-efi -p /EFI/BOOT -o $obj/grub.efi \
    efi_gop fat normal part_gpt probe regexp smbios test xnu
mcopy -i $efi $obj/grub.efi ::EFI/BOOT/BOOTX64.EFI
# Servers have their console on the serial port, and desktops on the display.
{ [ $config = desktop ] || echo 'set console=serial=3'; cat $root/boot/grub.cfg; } | mcopy -i $efi - ::EFI/BOOT/grub.cfg
mcopy -i $efi $obj/kernel.kc ::kernel

# OpenZFS imports the pool that grub.cfg names.
$root/boot/makefs.sh
/build/makefs/makefs -t zfs -s ${size}g -o poolname=canopy -o rootpath=/ -o bootfs=canopy $obj/root.img /build/root

rm -f $image
truncate -s $((size * 1024 + 514))M $image
sfdisk -q $image <<EOF
label: gpt
start=1MiB, size=512MiB, type=C12A7328-F81F-11D2-BA4B-00A0C93EC93B, name=EFI
size=${size}GiB, type=6A898CC3-1DD2-11B2-99A6-080020736631, name=ZFS
EOF
dd if=$efi of=$image bs=1M seek=1 conv=notrunc,sparse status=none
dd if=$obj/root.img of=$image bs=1M seek=513 conv=notrunc,sparse status=none
