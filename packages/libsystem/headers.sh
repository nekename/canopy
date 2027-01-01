#!/bin/bash
# Assembles the headers that libSystem is built with, and that programs will be, in /build/obj/libsystem/sdk. Called by
# build.sh.
set -euo pipefail

root=/canopy
src=/build/src
obj=/build/obj/libsystem
sdk=$obj/sdk
public=$sdk/usr/include
private=$sdk/usr/local/include
upstream=$root/upstream
puredarwin=$upstream/PureDarwin/src/Libraries

# The kernel's headers
rm -rf $sdk
mkdir -p $sdk
cp -a /build/dst/. $sdk/
cp /opt/xcode/SDKSettings.plist $sdk/
frameworks=$sdk/System/Library/Frameworks
ln -sfn A $frameworks/IOKit.framework/Versions/Current
ln -sfn Versions/Current/Headers $frameworks/IOKit.framework/Headers
ln -sfn Versions/Current/PrivateHeaders $frameworks/IOKit.framework/PrivateHeaders
ln -sfn B $frameworks/System.framework/Versions/Current
ln -sfn Versions/Current/PrivateHeaders $frameworks/System.framework/PrivateHeaders
mkdir -p $public/{architecture,arpa,bsm,mach-o,openlibm,os,rpcsvc} \
    $private/{AppleFeatures,SystemConfiguration,apfs,corecrypto,os,pthread,uuid}

# AvailabilityVersions, with the releases that PureDarwin adds to its list
rsync -a --delete --exclude=.git --exclude=/build $upstream/AvailabilityVersions/ $obj/AvailabilityVersions/
sed -n '/^# PureDarwin extension/,$p' $puredarwin/AvailabilityVersions/availability.dsl \
    >> $obj/AvailabilityVersions/availability.dsl
cmake -G Ninja -S $obj/AvailabilityVersions -B $obj/AvailabilityVersions/build \
    -DSRCROOT=$obj/AvailabilityVersions -DOBJROOT=$obj/AvailabilityVersions/build -DDSTROOT=$sdk -DAV_VERSION=157.2
ninja -C $obj/AvailabilityVersions/build install
cat >> $public/AvailabilityInternal.h <<'X'
#define __API_AVAILABLE_PLATFORM_xros(x) visionos,introduced=x
#define __API_DEPRECATED_PLATFORM_xros(x,y) visionos,introduced=x,deprecated=y
#define __API_UNAVAILABLE_PLATFORM_xros visionos,unavailable
#define DYLD_EXCLAVEKIT_UNAVAILABLE
X

# Projects without an Xcode project that xcbuild can read
cp -r $upstream/architecture/{alignment.h,byte_order.h,i386} $public/architecture/
cp -r $src/libplatform/include/{libkern,os,*.h} $public/
cp -r $src/libplatform/private/* $private/
cp -r $upstream/cctools-port/cctools/include/mach-o/* $public/mach-o/
cp $src/dyld/include/dlfcn.h $public/
cp $src/dyld/include/{dlfcn_private,objc-shared-cache}.h $private/
cp $src/dyld/include/mach-o/*.h $public/mach-o/
cp $upstream/libresolv/{dns,dns_util,nameser,resolv}.h $public/
cp $upstream/libresolv/arpa/*.h $public/arpa/
cp $upstream/openlibm/{include,src}/*.h $public/openlibm/
cp $upstream/openlibm/include/*.h $upstream/openlibm/src/{cdefs,types}-compat.h $public/
cp $src/Libsystem/alloc_once_private.h $private/os/
cp $upstream/corecrypto/*/include/corecrypto/*.h $private/corecrypto/
cp $upstream/xnu/EXTERNAL_HEADERS/{AssertMacros,ptrcheck}.h $public/
cp $upstream/xnu/libkern/os/log.h $public/os/
cp $upstream/configd/dnsinfo/dnsinfo.h $upstream/mDNSResponder/mDNSShared/dns_sd*.h $public/
for interface in $upstream/Librpcsvc/*.x; do
    name=$(basename "$interface" .x)
    cp "$interface" $public/rpcsvc/
    rm -f $public/rpcsvc/$name.h
    (cd $upstream/Librpcsvc && rpcgen -h $name.x) > $public/rpcsvc/$name.h
done

# Stand-ins for headers that Apple does not publish, mostly from PureDarwin
standins() {
    cp $puredarwin/libSystem/libc/include/{ConditionalMacros,MacTypes,math,sysdir}.h $puredarwin/libsandbox/include/sandbox.h $public/
    cp $puredarwin/libsystem_trace/os-include/os/{activity,state_private}.h $public/os/
    cp $src/libsystem_trace/{log,signpost}.h $private/os/
    cp $puredarwin/libSystem/libc/os/variant_private.h $private/os/
    cp $puredarwin/libSystem/libmalloc/compat-include/os/feature_private.h $private/os/
    cp $puredarwin/libSystem/pthread/compat-include/os/thread_self_restrict.h $private/os/
    cp $puredarwin/libdarwin/pd-compat-include/os/transaction_private.h $private/os/
    cp $puredarwin/libdarwin/pd-compat-include/bsm/libbsm.h $public/bsm/
    cp $puredarwin/libSystem/libc/pd-compat-include/apfs/apfs_fsctl.h $private/apfs/
    cp $puredarwin/libSystem/libdispatch/compat-include/pd_work_interval_instance.h $private/
    cp $puredarwin/CrashReporterClient/include/CrashReporterClient.h $private/
    cp $puredarwin/dyld4/compat-include/{rootless,libamfi}.h $private/
    cp -r $puredarwin/dyld4/compat-include/sandbox $private/
    cp -r $puredarwin/XPC/libxpc/include/* $public/
    cp $root/packages/libsystem/include/{TargetConditionals,complex,fenv}.h $public/
    cp $root/packages/libsystem/include/work_interval_instance.h $private/
    cp $root/packages/libsystem/include/os/log_private.h $private/os/
    # The kernel's copy also has the functions that libdispatch uses.
    cp $upstream/xnu/bsd/pthread/priority_private.h $private/pthread/
    touch $private/AppleFeatures/AppleFeatures.h
    echo '#include <stdint.h>' > $private/uuid/uuid_types.h
    cat >> $private/libamfi.h <<'X'
#define AMFI_DYLD_OUTPUT_ALLOW_DEVELOPMENT_VARS (1 << 7)
#define AMFI_DYLD_OUTPUT_ALLOW_EMBEDDED_VARS (1 << 8)
#define AMFI_DYLD_OUTPUT_ALLOW_LIBSYSTEM_OVERRIDE (1 << 9)
X
    # Features that Apple has not enabled for everyone
    echo '#define os_feature_enabled(domain, feature) false' >> $private/os/feature_private.h
    cat $root/packages/libsystem/include/xpc_extra.h >> $public/xpc/private.h
}
standins

headers() {
    echo "Installing the headers of $1 ($2)"
    log=$obj/$(basename "$1")-headers.log
    $root/packages/libsystem/xcodebuild.sh "$1" "$2" installhdrs "${@:3}" > "$log" 2>&1 ||
        { tail -n 30 "$log"; exit 1; }
}
headers xnu/libsyscall Build
headers Libc Libc
headers Libc libsystem_darwin.dylib
headers Libc libsystem_collections
headers libmalloc libsystem_malloc
headers libpthread libsystem_pthread INSTALLHDRS_SCRIPT_PHASE=YES
# Apple publishes this project's settings without their contents.
headers libdispatch libdispatch INSTALLHDRS_SCRIPT_PHASE=YES SDKROOT=macosx \
    PUBLIC_HEADERS_FOLDER_PATH=/usr/include/dispatch PRIVATE_HEADERS_FOLDER_PATH=/usr/local/include/dispatch \
    OS_PUBLIC_HEADERS_FOLDER_PATH=/usr/include/os OS_PRIVATE_HEADERS_FOLDER_PATH=/usr/local/include/os
headers libclosure Blocks-dynamic
headers Libinfo Libinfo
headers Libnotify libnotify PUBLIC_HEADERS_FOLDER_PATH=/usr/include PRIVATE_HEADERS_FOLDER_PATH=/usr/local/include
headers syslog libsystem_asl
headers copyfile copyfile
headers removefile removefile
headers CommonCrypto CommonCrypto
headers objc4 objc 'MACOSPUBLIC_OTHERWISEPRIVATE_HEADERS_FOLDER_PATH=$(DSTROOT)/usr/include/objc'
# Some of the projects have empty versions of these.
standins
