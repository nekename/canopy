#!/bin/bash
# Fetches the parts of FreeBSD's kernel that the extensions use into /build/src/freebsd. Runs in the container.
set -euo pipefail

root=/canopy
src=/build/src/freebsd

# The submodule only records the commit. It is never checked out, as most of FreeBSD is not needed.
commit=$(git -c safe.directory=$root -C $root rev-parse :upstream/freebsd)
url=$(git config -f $root/.gitmodules submodule.upstream/freebsd.url)
version="$commit $(sha256sum < "$0")"
[ "$(cat $src/version 2> /dev/null)" = "$version" ] && exit

rm -rf $src
git init -q $src
git -C $src remote add origin "$url"
git -C $src sparse-checkout set sys/cam sys/dev/{ahci,mmc,nvd,nvme,virtio} \
    sys/geom sys/kern sys/libkern sys/sys sys/tools
git -C $src fetch -q --depth 1 --filter=blob:none origin "$commit"
git -C $src checkout -q FETCH_HEAD
# FreeBSD's build also generates these: the functions through which drivers call each other's methods.
for interface in $src/sys/dev/virtio/{virtio_if,virtio_bus_if,pci/virtio_pci_if}.m; do
    (cd "$(dirname "$interface")" && awk -f $src/sys/tools/makeobjops.awk "$interface" -h &&
        awk -f $src/sys/tools/makeobjops.awk "$interface" -c)
done
echo "$version" > $src/version
