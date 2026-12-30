#!/bin/bash
# Builds the Darwin cross toolchain into /opt/toolchain (runs during the image build).
set -euo pipefail

prefix=/opt/toolchain
export CC=clang CXX=clang++

for project in iig-tools xcbuild; do
    for patch in /src/patches/$project/*.patch; do
        patch -d /src/$project -p1 < "$patch"
    done
done

for project in apple-libdispatch iig-tools kc-tools; do
    cmake -G Ninja -S /src/$project -B /tmp/$project -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=$prefix -DBUILD_TESTING=OFF
    ninja -C /tmp/$project install
done

cd /src/cctools-port/cctools
./configure --target=x86_64-apple-darwin25 --program-prefix= --prefix=$prefix \
    --with-libdispatch=$prefix --with-libblocksruntime=$prefix
make -j"$(nproc)"
make install

# Mach-O headers and library for XNU's host tools (see shims/host-cc).
cp -r include $prefix/host/cctools
cp libmacho/.libs/libmacho.a libstuff/.libs/libstuff.a $prefix/host/

cd /src/bootstrap_cmds/migcom.tproj
bison -y -d -o y.tab.c parser.y
flex -o lexxer.yy.c lexxer.l
/bin/bash /src/host-cc -std=gnu17 -w -DMIG_VERSION='"bootstrap_cmds-138"' -include sys/types.h -I. \
    error.c global.c header.c mig.c routine.c server.c statement.c string.c type.c user.c \
    utils.c y.tab.c lexxer.yy.c -o $prefix/bin/migcom
install -m 755 mig.sh $prefix/bin/mig

# xcbuild, which builds Apple's Xcode projects. The image adds the rest of its developer directory.
CC=gcc CXX=g++ cmake -G Ninja -S /src/xcbuild -B /tmp/xcbuild -DCMAKE_BUILD_TYPE=Release -DBUILD_TESTING=OFF \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.10 -DCMAKE_CXX_FLAGS="-include cstdint -include cstdlib"
DESTDIR=/tmp/xcbuild-install ninja -C /tmp/xcbuild install
xcode=/opt/xcode
mkdir -p $xcode/Library $xcode/Toolchains/XcodeDefault.xctoolchain/usr \
    $xcode/Platforms/MacOSX.platform/Developer/SDKs
cp -r /tmp/xcbuild-install/usr/local/usr $xcode/
cp -r /tmp/xcbuild-install/usr/local/Library/Xcode $xcode/Library/
ln -s $prefix/bin $xcode/Toolchains/XcodeDefault.xctoolchain/usr/bin
ln -s /build/obj/libsystem/sdk $xcode/Platforms/MacOSX.platform/Developer/SDKs/MacOSX.sdk
