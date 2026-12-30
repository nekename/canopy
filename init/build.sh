#!/bin/bash
# Builds s6 and the services into /build/init. Runs in the container, after libSystem.
set -euo pipefail

root=/canopy
obj=/build/obj/init
dst=/build/init
sdk=/build/obj/libsystem/sdk

$root/patches/apply.sh skalibs

# build <host|target> <make and configure variables...>
build() {
    local source dir=$obj/$1 usr=$obj/$1/root/usr flags=()
    [ $1 = host ] || flags=(--target=x86_64-apple-darwin --with-sysdep-devurandom=yes --with-sysdep-procselfexe=none
        --with-sysdep-posixspawnearlyreturn=no --with-sysdep-selectinfinite=no)
    rm -rf $dir/root
    mkdir -p $dir/root
    for project in skalibs execline s6 s6-rc s6-portable-utils; do
        source=$root/upstream/$project
        [ $project != skalibs ] || source=/build/src/skalibs
        rsync -a --delete --exclude=.git $source $dir/
        (cd $dir/$project &&
            ./configure --prefix=/usr --sysconfdir=/etc --disable-shared --with-sysdeps=$usr/lib/skalibs/sysdeps \
                --with-include=$usr/include --with-lib=$usr/lib "${flags[@]}" "${@:2}" &&
            make -j"$(nproc)" "${@:2}" && make install DESTDIR=$dir/root "${@:2}") > $dir/$project.log 2>&1 ||
            { tail -n 30 $dir/$project.log; exit 1; }
    done
}

# The host's copy compiles the service database.
build host CC=gcc
export CANOPY_CFLAGS="-isysroot $sdk -fdefine-target-os-macros"
build target CC=/opt/toolchain/bin/clang AR=llvm-ar RANLIB=llvm-ranlib STRIP=/opt/toolchain/bin/strip

rm -rf $dst
mkdir -p $dst/{run,tmp,usr/sbin,var/{log,tmp}}
chmod 1777 $dst/{tmp,var/tmp}
cp -a $obj/target/root/usr/{bin,libexec} $dst/usr/
cp -a $root/init/root/. $dst/
for program in check-libsystem reboot remount-root; do
    /opt/toolchain/bin/clang -fblocks -Os $root/init/$program.c -o $dst/usr/libexec/$program
done
/opt/toolchain/bin/clang -w -Os $root/upstream/system_cmds/sysctl/sysctl.c -o $dst/usr/sbin/sysctl
/opt/toolchain/bin/clang -Os $root/init/check-corefoundation.c -framework CoreFoundation -liconv \
    -o $dst/usr/libexec/check-corefoundation
$obj/host/root/usr/bin/s6-rc-compile $dst/etc/s6/compiled $root/init/services
