#!/bin/bash
# Copies a directory of upstream/ to /build/src with its patches applied, so that the submodules stay
# pristine: apply.sh <directory>. Runs in the container.
set -euo pipefail

name=$(basename "$1")
src=/build/src
mkdir -p $src/$name
rsync -a --delete --exclude=.git "/canopy/upstream/$1/" $src/$name.new/
for patch in /canopy/patches/$name/*.patch; do
    [ -e "$patch" ] || continue
    patch -d $src/$name.new -p1 --no-backup-if-mismatch -s < "$patch"
done
# Compare by checksum so that unchanged files keep their timestamps for incremental builds.
rsync -rlp --delete --checksum $src/$name.new/ $src/$name/
