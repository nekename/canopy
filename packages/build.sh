#!/bin/bash
# Builds packages with Redox's cookbook and publishes them in out/repo: build.sh [packages...], by default all that are
# in the server image. Runs in the container, after libSystem.
set -euo pipefail

root=/canopy
cookbook=/build/cookbook
sdk=/build/obj/libsystem/sdk
export CARGO_HOME=/build/cargo

for project in redox redoxer pkgutils redox-installer; do $root/patches/apply.sh $project; done
export CARGO_TARGET_DIR=/build/obj/cookbook
cargo build -q --locked --release --manifest-path /build/src/redox/Cargo.toml
cargo build -q --locked --release --manifest-path /build/src/redox-installer/Cargo.toml --no-default-features \
    --features installer --bin redox_installer
unset CARGO_TARGET_DIR

mkdir -p $cookbook/recipes
rsync -a --delete --filter='-p /*/*/'{source,target,ctrlc} $root/packages/recipes/ $cookbook/recipes/
# The cookbook only looks at when recipe.toml changed, and not at the files that go with it.
for recipe in $cookbook/recipes/*/*/recipe.toml; do
    newest=$(find "${recipe%/*}" \( -name source -o -name target \) -prune -o -type f -printf '%T@ %p\n' | sort -n | tail -1)
    touch -r "${newest#* }" "$recipe"
done
for project in $(sed -n 's|^path = "/build/src/\([^/]*\)"|\1|p' $cookbook/recipes/*/*/recipe.toml); do
    [ -d $root/upstream/$project ] || project=cosmic-epoch/$project
    $root/patches/apply.sh "$project"
    src=/build/src/$(basename "$project")
    { [ -e "$src/Cargo.lock" ] && grep -q "\"$src\"" $cookbook/recipes/{cosmic/*,core/starship,libs/librsvg}/recipe.toml; } || continue
    # These recipes change the crates that they use, which the cookbook only notices if the source changes as well.
    changes=$({
        cat $root/patches/crates.sh $root/patches/crates/unix $cookbook/recipes/cosmic/cosmic.sh
        sed -n '/^name/{N;s/name = "\(.*\)"\nversion = "\(.*\)"/\1-\2/p}' "$src/Cargo.lock" | while read -r crate; do
            [ ! -d "$root/patches/crates/$crate" ] || cat "$root/patches/crates/$crate"/*
        done
    } | sha256sum)
    [ "$(cat "$src.crates" 2> /dev/null)" = "$changes" ] || touch "$src"
    echo "$changes" > "$src.crates"
done

# TARGET and REDOXER_* are for the cookbook, the others for the compilers that it runs.
export TARGET=x86_64-apple-darwin REDOXER_USE_CLANG=1 REDOXER_TOOLCHAIN COOKBOOK_COMPRESSED=true COOKBOOK_VERBOSE=false \
    COOKBOOK_LOGS=true COOKBOOK_CLEAN_BUILD=true CI=1
REDOXER_TOOLCHAIN=$(rustc --print sysroot)
# Otherwise, libtool takes the linker for GNU ld.
export lt_cv_prog_gnu_ld=no
export CANOPY_SDK=$sdk CANOPY_CFLAGS="-isysroot $sdk -fdefine-target-os-macros" SDKROOT=$sdk MACOSX_DEPLOYMENT_TARGET=26.5
cd $cookbook
[ $# != 0 ] || set -- --filesystem=$root/packages/server.toml
# The key that signs the packages is kept apart from what make clean deletes. The first build creates it.
mkdir -p build
[ ! -e /keys/id_ed25519.toml ] || cp /keys/id_ed25519*.toml build/
/build/obj/cookbook/release/repo cook --with-package-deps "$@"
[ -e /keys/id_ed25519.toml ] || cp build/id_ed25519*.toml /keys/

mkdir -p $root/out/repo
cp build/id_ed25519.pub.toml repo/
rsync -a --delete repo/ $root/out/repo/
