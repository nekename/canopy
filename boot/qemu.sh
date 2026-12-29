#!/bin/bash
# Boots out/boot.img in QEMU with the serial console on the terminal. Runs in the container.
set -euo pipefail

vars=$(mktemp)
cp /usr/share/OVMF/OVMF_VARS_4M.fd "$vars"
exec qemu-system-x86_64 -machine q35 -cpu Skylake-Client -m 2G -nographic -no-reboot \
    -drive if=pflash,format=raw,readonly=on,file=/usr/share/OVMF/OVMF_CODE_4M.fd \
    -drive if=pflash,format=raw,file="$vars" \
    -drive format=raw,file=/canopy/out/boot.img "$@"
