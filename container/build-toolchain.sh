#!/bin/bash
# Builds the Darwin cross toolchain into /opt/toolchain (runs during the image build).
set -euo pipefail

prefix=/opt/toolchain
export CC=clang CXX=clang++

for patch in /src/patches/iig-tools/*.patch; do
    patch -d /src/iig-tools -p1 < "$patch"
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
