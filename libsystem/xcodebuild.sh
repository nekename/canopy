#!/bin/bash
# Builds a target of one of Apple's Xcode projects for libSystem:
# xcodebuild.sh <project in /build/src> <target> <build|installhdrs> [settings...]
# Headers go to the SDK, everything else to /build/obj/libsystem/<project>/out.
set -euo pipefail

src=/build/src/$1
target=$2
action=$3
shift 3
obj=/build/obj/libsystem/$(basename "$src")
sdk=/build/obj/libsystem/sdk
export DEVELOPER_DIR=/opt/xcode MIGCOM=/opt/toolchain/bin/migcom

executor=ninja
out=$obj/out
if [ "$action" = installhdrs ]; then
    executor=simple
    # Some projects process everything that is installed, so give each its own directory.
    rm -rf "$obj/headers"
    mkdir -p "$obj"/headers/usr/{,local/}include "$obj/headers/usr/local/include/CommonCrypto"
    out=$obj/headers
fi

cd "$src"
/opt/xcode/usr/bin/xcodebuild -project ./*.xcodeproj -target "$target" -configuration Release "$action" \
    -executor $executor -sdk macosx ARCHS=x86_64 ONLY_ACTIVE_ARCH=NO SRCROOT="$src" OBJROOT="$obj/obj" SYMROOT="$obj/sym" \
    CONFIGURATION_BUILD_DIR="$out" DSTROOT="$obj/headers" CODE_SIGNING_ALLOWED=NO BUILD_VARIANTS=normal \
    GCC_TREAT_WARNINGS_AS_ERRORS=NO SUPPORTS_TEXT_BASED_API=NO LLVM_LTO=NO \
    WARNING_CFLAGS="-w -Wno-int-conversion -Wno-incompatible-function-pointer-types" "$@"

if [ "$action" = installhdrs ]; then cp -a "$obj/headers/." $sdk/; fi
