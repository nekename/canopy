#!/bin/bash
# Builds FreeBSD's makefs, which creates ZFS pools from directories, into /build/makefs. Runs in the container.
set -euo pipefail

root=/canopy
src=/build/src/makefs
out=/build/makefs

# The submodule is never checked out, as makefs needs only a small part of FreeBSD.
commit=$(git -c safe.directory=$root -C $root rev-parse :upstream/freebsd)
url=$(git config -f $root/.gitmodules submodule.upstream/freebsd.url)
version="$commit $(cat "$0" $root/patches/freebsd/*.patch | sha256sum)"
[ "$(cat $out/version 2> /dev/null)" = "$version" ] && exit

rm -rf $src $out
git init -q $src
git -C $src remote add origin "$url"
git -C $src sparse-checkout set contrib/{libc-pwcache,mknod,mtree} include lib/libc/{stdlib,string} lib/libnetbsd \
    stand/libsa sys/cddl/boot sys/kern sys/sys tools/build/cross-build usr.sbin/makefs
git -C $src fetch -q --depth 1 --filter=blob:none origin "$commit"
git -C $src checkout -q FETCH_HEAD
for patch in $root/patches/freebsd/*.patch; do patch -d $src -p1 -s < "$patch"; done

# FreeBSD has headers for building its tools on Linux, to which its makefiles add some of its own.
cd $src
include=$out/include
mkdir -p $include/sys
cp sys/sys/{bitcount,bitstring,queue,sbuf,tree}.h $include/sys/
cp include/{bitstring,getopt,mpool,stringlist}.h contrib/libc-pwcache/pwcache.h $include/
touch $include/{libc_private,namespace,un-namespace}.h
echo '#include <bsd/vis.h>' > $include/vis.h

clang -w -O2 -std=gnu11 -o $out/makefs -D_GNU_SOURCE -DHAVE_ZFS -DDEFAULT_FSTYPE='"zfs"' \
    -DHAVE_NBTOOL_CONFIG_H=1 -DLIBBSD_NETBSD_VIS -D_getprogname=getprogname -include bsd/err.h \
    -Iusr.sbin/makefs -Iusr.sbin/makefs/zfs -Istand/libsa -Isys/cddl/boot -Icontrib/mtree -Icontrib/mknod \
    -Ilib/libnetbsd -Itools/build/cross-build/include/linux -Itools/build/cross-build/include/common -I$include \
    usr.sbin/makefs/{makefs,mtree,walk,zfs}.c usr.sbin/makefs/zfs/{dsl,fs,objset,vdev,zap}.c \
    stand/libsa/zfs/nvlist.c contrib/mtree/{getid,misc,spec}.c contrib/mknod/pack_dev.c \
    contrib/libc-pwcache/pwcache.c lib/libc/stdlib/{getopt,getopt_long}.c lib/libc/string/flsll.c \
    lib/libnetbsd/{efun,strsuftoll,util}.c sys/kern/subr_sbuf.c tools/build/cross-build/fflags.c -lbsd
echo "$version" > $out/version
