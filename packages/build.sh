#!/bin/bash
# Builds packages with Redox's cookbook and publishes them in out/repo: build.sh [packages...], by default all that are
# in the image. Runs in the container, after libSystem.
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
rsync -a --delete --exclude=/*/*/{source,target,ctrlc} $root/packages/recipes/ $cookbook/recipes/
for project in $(sed -n 's|^path = "/build/src/\(.*\)"|\1|p' $cookbook/recipes/*/*/recipe.toml); do
    $root/patches/apply.sh "$project"
done

# TARGET and REDOXER_* are for the cookbook, the others for the compilers that it runs.
export TARGET=x86_64-apple-darwin REDOXER_USE_CLANG=1 REDOXER_TOOLCHAIN COOKBOOK_COMPRESSED=true COOKBOOK_VERBOSE=false \
    COOKBOOK_LOGS=true COOKBOOK_CLEAN_BUILD=true CI=1
REDOXER_TOOLCHAIN=$(rustc --print sysroot)
export CANOPY_SDK=$sdk CANOPY_CFLAGS="-isysroot $sdk -fdefine-target-os-macros" SDKROOT=$sdk MACOSX_DEPLOYMENT_TARGET=26.5
cd $cookbook
[ $# != 0 ] || set -- --filesystem=$root/packages/canopy.toml
/build/obj/cookbook/release/repo cook --with-package-deps "$@"

mkdir -p $root/out/repo
cp build/id_ed25519.pub.toml repo/
rsync -a --delete repo/ $root/out/repo/
