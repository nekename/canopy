#!/bin/bash
# Downloads the crates that a Rust project's lock file names into its directory vendor, changes them for Canopy, and
# makes Cargo use them: crates.sh <directory>. The changes are the patches in patches/crates/<crate>-<version>, the
# conditions of the crates that patches/crates/unix lists and the names of libraries. Runs in the container.
set -euo pipefail

patches=/canopy/patches/crates
cd "$1"
rm -rf vendor
mkdir -p .cargo
cargo vendor --versioned-dirs vendor 2> /dev/null > .cargo/config.toml
declare -A unix
while read -r name system; do
    unix[$name]=${system:-none}
done < <(grep -v '^#' $patches/unix)
for crate in vendor/*/; do
    crate=$(basename "$crate")
    system=${unix[$(sed -E 's/-[0-9]+\.[0-9].*//' <<< "$crate")]:-}
    # Libraries that are loaded by name are called libexample.1.dylib on Darwin instead of libexample.so.1.
    libraries=$(grep -rlE '"lib[^" ]+\.so[0-9.]*"' "vendor/$crate" --include='*.rs' || true)
    [ -n "$system$libraries" ] || [ -d "$patches/$crate" ] || continue
    [ -z "$libraries" ] || sed -i -E 's/"(lib[^" ]+)\.so([0-9.]*)"/"\1\2.dylib"/g' $libraries
    if [ -n "$system" ]; then
        find "vendor/$crate" \( -name '*.rs' -o -name Cargo.toml \) -exec sed -i -E \
            -e 's/(target_os ?= ?\\?")macos/\1apple/g; s/(target_vendor ?= ?\\?")apple/\1none/g' \
            -e 's/(target_os ?= ?\\?")'"$system"'(\\?")/\1macos\2/g' {} +
    fi
    for patch in "$patches/$crate"/*.patch; do
        [ ! -e "$patch" ] || patch -d "vendor/$crate" -p1 --no-backup-if-mismatch -s < "$patch"
    done
    # Cargo refuses crates that differ from their checksums.
    sed -i 's/"files":{[^}]*}/"files":{}/' "vendor/$crate/.cargo-checksum.json"
done
