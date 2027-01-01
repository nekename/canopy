#!/bin/bash
# Boots the server image, or the one that IMAGE names, in QEMU with the serial console on the terminal. The desktop's
# display is on VNC port 5900. Runs in the container.
set -euo pipefail

vars=$(mktemp)
cp /usr/share/OVMF/OVMF_VARS_4M.fd "$vars"
machine=(-m 2G -nographic)
[ "${IMAGE:-}" != desktop ] ||
    machine=(-m 4G -smp 4 -serial mon:stdio -vnc :0 -device virtio-vga -vga none -device qemu-xhci -device usb-tablet)
exec qemu-system-x86_64 -machine q35 -cpu Skylake-Client "${machine[@]}" -no-reboot \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
    -drive if=pflash,format=raw,file="$vars" \
    -drive format=raw,file=/canopy/out/${IMAGE:-server}.img "$@"
