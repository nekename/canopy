#!/bin/bash
# Lays out what belongs on the EFI system partition, with the scripts that put it there: build.sh <directory with GRUB>
# <output>. The recipe runs it.
set -euo pipefail

grub=$1 out=$2
source=$(dirname "$0")
branding=/canopy/branding
boot=$out/usr/share/bootloader/EFI/BOOT
theme=$boot/theme
mkdir -p "$theme" "$out/usr/libexec"
cp "$source"/libexec/* "$out/usr/libexec/"

lib=$(dirname "$(find "$grub/" -path '*/x86_64-efi/modinfo.sh')")
"$grub/bin/grub-mkimage" -d "$lib" -O x86_64-efi -p /EFI/BOOT -o "$boot/BOOTX64.EFI" \
    configfile efi_gop fat gfxmenu gfxterm_background normal part_gpt png probe regexp smbios test xnu
"$grub/bin/grub-script-check" "$source/grub.cfg"
cp "$source/grub.cfg" "$boot/"

# The pictures and fonts of the menu
cp "$source/theme.txt" "$theme/"
rsvg-convert -w 160 $branding/leaf.svg -o "$theme/leaf.png"
python3 $branding/wallpaper.py --dark | rsvg-convert -w 1920 -o "$theme/background.png"
# The highlight is in three parts, as GRUB stretches the middle one.
for part in w:0:8 c:8:1 e:9:8; do
    IFS=: read -r name x width <<< $part
    echo "<svg xmlns='http://www.w3.org/2000/svg' width='$width' height='40' viewBox='$x 0 $width 40'>
        <rect width='17' height='40' rx='8' fill='#15843f'/></svg>" | rsvg-convert -o "$theme/select_$name.png"
done
# GRUB's bar is at least 28 pixels high.
for bar in track:17462f progress:45d65f; do
    echo "<svg xmlns='http://www.w3.org/2000/svg' width='1' height='28'>
        <rect y='11' width='1' height='6' fill='#${bar#*:}'/></svg>" | rsvg-convert -o "$theme/${bar%:*}_c.png"
done
for font in open-sans/OpenSans-Regular:14 open-sans/OpenSans-Regular:18 noto/NotoSansMono-Regular:16; do
    IFS=: read -r file points <<< $font
    "$grub/bin/grub-mkfont" -s $points -r 0x20-0x7e,0xa0-0xff,0x2190-0x2193,0x2500-0x257f \
        -o "$theme/$(basename $file)-$points.pf2" /usr/share/fonts/truetype/$file.ttf
done
