#!/bin/bash
# Builds the locales from FreeBSD's definitions with Apple's localedef into /build/locales. Runs in the container, after
# libSystem.
set -euo pipefail

root=/canopy
src=/build/src/locales
obj=/build/obj/locales
dst=/build/locales
sdk=/build/obj/libsystem/sdk

# The submodule is never checked out, as only a small part of FreeBSD is needed.
commit=$(git -c safe.directory=$root -C $root rev-parse :upstream/freebsd)
url=$(git config -f $root/.gitmodules submodule.upstream/freebsd.url)
version="$commit $(cat "$0" $root/upstream/adv_cmds/localedef/*.[chy] | sha256sum)"
[ "$(cat $obj/version 2> /dev/null)" = "$version" ] && exit

echo "Building the locales"
rm -rf $src $obj $dst
git init -q $src
git -C $src remote add origin "$url"
git -C $src sparse-checkout set share/{coll,ctype,monet,msg,numeric,time}def share/{coll,monet,msg,numeric}def_unicode \
    tools/tools/locale/etc/final-maps
git -C $src fetch -q --depth 1 --filter=blob:none origin "$commit"
git -C $src checkout -q FETCH_HEAD

# localedef runs on the build machine, which lacks some of Apple's headers.
include=$obj/include
mkdir -p $include/{libkern,machine,out}
touch $include/{xlocale,_bounds,runetype}.h $include/{libkern/OSByteOrder,machine/endian}.h
cp $sdk/usr/include/_ctype.h $include/
cat > $include/apple.h <<'EOF'
#include <endian.h>
#include <limits.h>
#include <spawn.h>
#include <stdint.h>
#include <sys/types.h>
#include <bsd/sys/cdefs.h>
#define __APPLE__ 1
#define __unused __attribute__((unused))
#define _LIBC_SINGLE_BY_DEFAULT()
#undef COLL_WEIGHTS_MAX
#define OSSwapHostToBigInt32 __builtin_bswap32
#define OSSwapHostToLittleInt32
/* None of the definitions copies from an installed locale, which would run Apple's locale. */
#define POSIX_SPAWN_CLOEXEC_DEFAULT 0
#define posix_spawnattr_t void *
#define posix_spawn_file_actions_t void *
#define posix_spawn_file_actions_init(actions) ENOSYS
#define _PATH_LOCALE "/usr/share/locale"
#define __darwin_wchar_t int32_t
/* In place of xlocale_private.h, which needs the rest of Libc */
#define _XLOCALE_PRIVATE_H_
#define XLOCALE_DEF_VERSION_LEN 12
#define COLL_WEIGHTS_MAX 10
struct xlocale_component { char unused; };
EOF
bison -d -o $include/out/parser.c $root/upstream/adv_cmds/localedef/parser.y
clang -w -O2 -std=gnu11 -D_GNU_SOURCE -include $include/apple.h -I$include -I$include/out \
    -I$root/upstream/adv_cmds/localedef{,/libc} -o $obj/localedef \
    $root/upstream/adv_cmds/localedef/*.c $include/out/parser.c -lbsd

# list <makefile> <variable> prints the values that FreeBSD's makefile adds to a variable, one addition per line.
list() {
    sed -n "s/^$2+=[[:space:]]*//p" "$1" | sed 's/[[:space:]]*#.*//'
}
locales=$dst/usr/share/locale
maps=$src/tools/tools/locale/etc/final-maps
# compile <category> <source> <locale> <options...>
compile() {
    local map=${3#*.}
    mkdir -p $locales/$3
    # It exits with 1 after warnings.
    (cd $obj && ./localedef -D -U -f $maps/map.${map%@*} -i $2 "${@:4}" $3) > $obj/$3.$1.log 2>&1 || [ $? = 1 ]
    mv $obj/$3.$1 $locales/$3/$1
}
for dir in $src/share/*def*; do
    makefile=$dir/Makefile
    case $(basename $dir) in
        ctypedef) category=LC_CTYPE options=(-c -w $maps/widths.txt) ;;
        colldef*) category=LC_COLLATE options=(-V "$(sed -n 's/^CLDR_VERSION=[^"]*"\(.*\)"/\1/p' $makefile)") ;;
        monetdef*) category=LC_MONETARY ;;
        msgdef*) category=LC_MESSAGES ;;
        numericdef*) category=LC_NUMERIC ;;
        timedef) category=LC_TIME ;;
    esac
    # Some locales are compiled from the source of another.
    { list $makefile LOCALES_MAPPED; list $makefile SYMPAIRS | sed 's/\.src//g'; } > $obj/pairs
    { cat $obj/pairs; list $makefile LOCALES | awk 'FILENAME != "-" { seen[$2]; next } !($1 in seen) { print $1, $1 }' $obj/pairs -
    } | while read -r from to; do
        if [ $category = LC_CTYPE ] || [ $category = LC_COLLATE ]; then
            compile $category $dir/$from.src $to "${options[@]}" &
            [ "$(jobs -rp | wc -l)" -lt "$(nproc)" ] || wait -n
        else
            mkdir -p $locales/$to
            grep -v -E '^(#$|#[ ])' $dir/$from.src > $locales/$to/$category
        fi
    done
    list $makefile SAME | while read -r from to; do
        mkdir -p $locales/$to
        ln -s ../$from/$category $locales/$to/$category
    done
done

# Libc expects the messages in a directory, for which the links have to go one level further up.
for file in $locales/*/LC_MESSAGES; do
    if [ -L $file ]; then
        target=$(readlink $file)
        rm $file
        mkdir $file
        ln -s ../$target/LC_MESSAGES $file/LC_MESSAGES
    else
        mv $file $file.tmp
        mkdir $file
        mv $file.tmp $file/LC_MESSAGES
    fi
done
echo "$version" > $obj/version
