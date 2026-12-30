#!/bin/bash
# Builds Apple's ICU as libicucore. Called by build.sh.
set -euo pipefail

root=/canopy
src=/build/src/ICU/icu/icu4c/source
obj=/build/obj/corefoundation/icu
dst=/build/corefoundation
sdk=/build/obj/libsystem/sdk
tools=/opt/toolchain/bin

$root/patches/apply.sh ICU

# The settings of Apple's makefile, which only runs on macOS
settings=(-DU_SHOW_CPLUSPLUS_API=1 -DU_SHOW_INTERNAL_API=1 -DU_TIMEZONE=timezone '-DICU_DATA_DIR=\"/usr/share/icu\"'
    '-DU_TIMEZONE_FILES_DIR=\"/var/db/timezone/icutz\"' '-DU_TIMEZONE_PACKAGE=\"icutz44l\"' -DUCONFIG_NO_MF2=1 -Os
    -fno-exceptions -fvisibility=hidden -w)

# configure <directory> <options and variables...>
configure() {
    mkdir -p $1/lib
    [ -e $1/Makefile ] || (cd $1 && $src/configure --disable-renaming --disable-extras --disable-layout \
        --disable-samples --disable-tests --with-data-packaging=archive CPPFLAGS=-DSTD_INSPIRED CFLAGS="${settings[*]}" \
        CXXFLAGS="${settings[*]} -std=c++17 -fvisibility-inlines-hidden" "${@:2}") > $1.log 2>&1 || { tail -n 30 $1.log; exit 1; }
    cp $src/common/Makefile.local $1/common/
    cp $src/i18n/Makefile.local $1/i18n/
}

# The host's copy builds the data.
echo "Building ICU's data"
configure $obj/host CC=clang CXX=clang++
make -C $obj/host -j"$(nproc)" > $obj/data.log 2>&1 || { grep -m 10 -A 5 'error:\|\*\*\*' $obj/data.log; exit 1; }

echo "Building ICU"
configure $obj/target --host=x86_64-apple-darwin25 --with-cross-build=$obj/host CC=$tools/clang CXX=$tools/clang++ \
    AR=llvm-ar RANLIB=llvm-ranlib
for part in stubdata common i18n io; do
    make -C $obj/target/$part -j"$(nproc)" > $obj/$part.log 2>&1 ||
        { grep -m 10 -A 5 'error:\|\*\*\*\|Undefined' $obj/$part.log; exit 1; }
done
$tools/clang++ -dynamiclib -current_version 78.1 -compatibility_version 1 -install_name /usr/lib/libicucore.A.dylib \
    -Wl,-dead_strip -Wl,-unexported_symbols_list,$src/common/common_weakexterns.unexports \
    -Wl,-unexported_symbols_list,$src/i18n/i18n_weakexterns.unexports \
    $obj/target/{stubdata,common,i18n,io}/*.o -o $dst/usr/lib/libicucore.A.dylib
ln -s libicucore.A.dylib $dst/usr/lib/libicucore.dylib
install -D -m 644 $obj/host/data/out/icudt78l.dat -t $dst/usr/share/icu/

mkdir -p $sdk/usr/include/unicode
cp $src/{common,i18n,io}/unicode/*.h $sdk/usr/include/unicode/
cp -a $dst/usr/lib/libicucore* $sdk/usr/lib/
