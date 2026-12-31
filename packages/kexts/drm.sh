#!/bin/bash
# Assembles the graphics drivers in /build/src/drm-kmod: FreeBSD's port of Linux's, and nouveau and virtio-gpu, which it
# lacks, from Linux itself. Leaves out what is only available under the GPL. Runs in the container.
set -euo pipefail
shopt -s nullglob

root=/canopy
src=/build/src/drm-kmod
puredarwin=$root/upstream/PureDarwin
drm=$puredarwin/src/Kernel/fbsdkpi/drm

for project in drm-kmod linux umr; do $root/patches/fetch.sh $project; done
version=$(cat /build/fetch/{drm-kmod,linux,umr}/.git/version $drm/*.patch $drm/drm-kmod-remove.txt "$0" \
    $root/patches/drm-kmod/*.patch | sha256sum)
[ "$(cat $src/version 2> /dev/null)" != "$version" ] || exit 0

rm -rf $src
rsync -a --exclude=.git /build/fetch/drm-kmod/ $src/
rsync -a /build/fetch/linux/{drivers,include} $src/

# PureDarwin replaces files that are under the GPL or do not say what licence they are under.
cd $src
grep -v '^#' $drm/drm-kmod-remove.txt | xargs rm -rf
for patch in $drm/{drm-kmod-pd,drm-kmod-i915-pd,drm-kmod-radeon-pd,drm-kmod-rdna4-pd,linux-nouveau-pd}.patch \
    $root/patches/drm-kmod/*.patch; do
    patch -p1 --no-backup-if-mismatch -s < "$patch"
done
cp -r $drm/nouveau/. drivers/gpu/drm/nouveau/

# Generate the registers of AMD's RDNA 4 displays from AMD's database, and the lists of registers that radeon lets
# programs set from their sources.
python3 $puredarwin/nix/pkgs/gpu/umr-sh-mask.py write /build/fetch/umr/database/ip/dcn_4_1_0.reg /build/fetch/umr/LICENSE \
    drivers/gpu/drm/amd/include/asic_reg/dcn/dcn_4_1_0_sh_mask.h
cd drivers/gpu/drm/radeon
rm -f radeon_freebsd.c radeon_trace_freebsd.h ./*_reg_safe.h
gcc -o mkregtable mkregtable.c
for table in reg_srcs/*; do ./mkregtable "$table" > "$(basename "$table")_reg_safe.h"; done
echo "$version" > $src/version
