#!/bin/bash
# Builds GRUB as an EFI program into /build/grub. Runs in the container.
set -euo pipefail

root=/canopy
src=/build/src/grub
out=/build/grub

version=$(cat "$0" $root/patches/grub/*.patch <(git -c safe.directory='*' -C $root rev-parse :upstream/grub :upstream/gnulib) | sha256sum)
[ "$(cat $out/version 2> /dev/null)" = "$version" ] && exit

rm -rf $out
mkdir -p $out/obj
$root/patches/apply.sh grub
$root/patches/apply.sh gnulib
cd $src
./bootstrap --no-git --skip-po --gnulib-srcdir=/build/src/gnulib
cd $out/obj
$src/configure --target=x86_64-linux-gnu --with-platform=efi --prefix=$out --disable-werror --disable-nls \
    --enable-grub-mkfont
make -j"$(nproc)"
make install
echo "$version" > $out/version
