#!/bin/bash
# Builds ICU, libiconv, CoreFoundation and the time zones into /build/corefoundation. Runs in the container, after libSystem.
set -euo pipefail

root=/canopy
obj=/build/obj/corefoundation
dst=/build/corefoundation
sdk=/build/obj/libsystem/sdk
export CANOPY_SDK=$sdk CANOPY_CFLAGS="-isysroot $sdk -fdefine-target-os-macros"

rm -rf $dst
mkdir -p $obj $dst/usr/{bin,lib,share}
$root/corefoundation/icu.sh

# project <target> builds one of libiconv's
project() {
    local log="$obj/libiconv-$1.log"
    $root/libsystem/xcodebuild.sh libiconv "$1" build > "$log" 2>&1 ||
        { grep -E -A 10 'error:|Undefined symbols' "$log" || tail -n 30 "$log"; exit 1; }
}
echo "Building libiconv"
$root/patches/apply.sh libiconv
out=/build/obj/libsystem/libiconv/out
rm -rf $out
mkdir -p $dst/usr/lib/i18n
cp /build/src/libiconv/citrus/iconv.h /build/src/libiconv/libcharset/{libcharset,localcharset}.h $sdk/usr/include/
# libiconv includes this one.
project charset
cp $out/libcharset.1.dylib $sdk/usr/lib/
ln -sf libcharset.1.dylib $sdk/usr/lib/libcharset.dylib
for target in libiconv iconv iconv_none iconv_std mapper_{646,none,parallel,serial,std,zone} BIG5 DECHanyu \
    DECKanji EUC EUCTW GBK2K HZ ISO2022 JOHAB MSKanji UES UTF1632 UTF7 UTF8 UTF8MAC VIQR ZW; do
    project $target
done
mv $out/lib{charset.1,iconv.2}.dylib $dst/usr/lib/
ln -s libcharset.1.dylib $dst/usr/lib/libcharset.dylib
ln -s libiconv.2.dylib $dst/usr/lib/libiconv.dylib
cp $out/*.dylib $dst/usr/lib/i18n/
cp $out/iconv $dst/usr/bin/
rsync -a --exclude=README /build/src/libiconv/i18n $dst/usr/share/
cp -a $dst/usr/lib/lib{charset,iconv}* $sdk/usr/lib/

echo "Building CoreFoundation"
$root/patches/apply.sh swift-corelibs-foundation
source=/build/src/swift-corelibs-foundation/Sources/CoreFoundation
framework=System/Library/Frameworks/CoreFoundation.framework
rm -rf $sdk/$framework
mkdir -p $obj/cf/include $sdk/$framework/Versions/A
cp -r $source/include $sdk/$framework/Versions/A/Headers
ln -s A $sdk/$framework/Versions/Current
ln -s Versions/Current/Headers $sdk/$framework/Headers
# Swift's copy of ICU has its headers in another directory.
ln -sfn $sdk/usr/include/unicode $obj/cf/include/_foundation_unicode
sed 's/$(EXECUTABLE_NAME)/CoreFoundation/; s/$(CURRENT_PROJECT_VERSION)/6.4.4/' $source/Info.plist > $obj/cf/Info.plist
tools=/opt/toolchain/bin
cmake -G Ninja -S $root/corefoundation -B $obj/cf -DCMAKE_BUILD_TYPE=Release -DCMAKE_SYSTEM_NAME=Darwin \
    -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_OSX_ARCHITECTURES=x86_64 -DCMAKE_OSX_SYSROOT=$sdk \
    -DCMAKE_OSX_DEPLOYMENT_TARGET=26.5 -DCMAKE_C_COMPILER=$tools/clang \
    > $obj/cf.log
ninja -C $obj/cf >> $obj/cf.log 2>&1 || { grep -E -A 5 'error:|Undefined' $obj/cf.log; exit 1; }
mkdir -p $dst/System/Library/Frameworks
cp -a $obj/cf/CoreFoundation.framework $dst/System/Library/Frameworks/
cp $dst/$framework/Versions/A/CoreFoundation $sdk/$framework/Versions/A/
ln -s Versions/Current/CoreFoundation $sdk/$framework/CoreFoundation

# The time zones, in the directory where macOS has them
zones=var/db/timezone/zoneinfo
mkdir -p $dst/{etc,$zones}
(cd $root/upstream/tz && zic -b fat -d $dst/$zones africa antarctica asia australasia europe northamerica southamerica \
    etcetera factory backward && cp iso3166.tab zone.tab zone1970.tab $dst/$zones/)
ln -s /$zones $dst/usr/share/zoneinfo
ln -s /$zones/UTC $dst/etc/localtime
