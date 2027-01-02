#!/bin/bash
# Builds dyld and libSystem into /build/libsystem. Runs in the container, after the kernel.
set -euo pipefail

root=/canopy
obj=/build/obj/libsystem
sdk=$obj/sdk
dst=/build/libsystem
cmake=$obj/cmake
llvm=$obj/llvm/install/lib
clang=/opt/toolchain/bin/clang
export CANOPY_SDK=$sdk CANOPY_CFLAGS=-fdefine-target-os-macros

mkdir -p $obj
for project in CommonCrypto Libc Libinfo Libnotify Libsystem PureDarwin/src/Libraries/libsystem_trace \
    PureDarwin/src/Libraries/XPC/libxpc configd copyfile dyld libclosure libdispatch libmalloc libplatform \
    libpthread mDNSResponder objc4 removefile syslog xnu; do
    $root/patches/apply.sh $project
done
cp -p $root/upstream/PureDarwin/src/Libraries/libSystem/libc/gen/crypt_sha512.c /build/src/Libc/gen/
$root/packages/libsystem/headers.sh
$root/packages/libsystem/llvm.sh

tools=/opt/toolchain/bin
cmake -G Ninja -S $root/packages/libsystem -B $cmake -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY \
    -DCMAKE_SYSTEM_NAME=Darwin -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_OSX_ARCHITECTURES=x86_64 \
    -DCMAKE_OSX_SYSROOT=$sdk -DCMAKE_OSX_DEPLOYMENT_TARGET=26.5 \
    -DCMAKE_C_COMPILER=$tools/clang -DCMAKE_CXX_COMPILER=$tools/clang++ -DCMAKE_ASM_COMPILER=$tools/clang \
    -DCMAKE_AR=/usr/bin/llvm-ar -DCMAKE_RANLIB=/usr/bin/llvm-ranlib -DCMAKE_INSTALL_NAME_TOOL=$tools/install_name_tool
ninja -C $cmake

libraries=$sdk/usr/lib/system
mkdir -p $libraries $sdk/usr/local/lib
cp $cmake/libCrashReporterClient.a $sdk/usr/local/lib/

# project <project> <target> [settings...] builds an Xcode target
project() {
    echo "Building $1 ($2)"
    local log="$obj/$(basename "$1")-${2// /-}.log"
    $root/packages/libsystem/xcodebuild.sh "$1" "$2" build "${@:3}" > "$log" 2>&1 ||
        { grep -E -A 10 'error:|Undefined symbols' "$log" || tail -n 30 "$log"; exit 1; }
}

# project_library <project> <target> <name> [settings...] does so for a library of libSystem
project_library() {
    local out=$obj/$(basename "$1")/out
    rm -rf "$out/lib$3.dylib"
    project "$1" "$2" "${@:4}"
    cp "$out/lib$3.dylib" $output/
}

# library <name> [inputs and options...] links one from the objects that CMake built. The linker leaves out the
# libraries that it does not use.
library() {
    echo "Linking $1"
    local others=() objects
    objects=$(find $cmake/CMakeFiles -path "*/$1_objects.dir/*.o")
    [[ $objects || $* = *-force_load* ]] || { echo "No objects for $1"; exit 1; }
    for other in commonCrypto compiler_rt corecrypto dispatch dyld macho system_{asl,blocks,c,configuration,darwin} \
        system_{info,kernel,m,malloc,notify,platform,pthread,sandbox,trace} unwind xpc; do
        [ $other = "$1" ] || others+=(-l$other)
    done
    $clang -dynamiclib -nostdlib -isysroot $sdk -install_name "/usr/lib/system/lib$1.dylib" -umbrella System \
        -compatibility_version 1 -current_version 1 -L$libraries -L$sdk/usr/local/lib -lCrashReporterClient \
        $objects "${@:2}" \
        -Wl,-dead_strip_dylibs -Wl,-upward-lobjc -Wl,-upward-lc++abi "${others[@]}" -o "$output/lib$1.dylib"
}

# cxx <directory> links the C++ library. LLVM's lists keep dyld from mixing it up with another copy that a program has.
cxx() {
    local name inputs lists=/build/src/llvm/libcxx/lib
    for name in c++abi:c++abi c++.1:c++; do
        inputs=(-Wl,-force_load,$llvm/lib${name#*:}.a)
        [ $name = c++abi:c++abi ] || inputs+=(-Wl,-reexport_library,$1/libc++abi.dylib
            -Wl,-unexported_symbols_list,$lists/libc++unexp.exp -Wl,-force_symbols_not_weak_list,$lists/notweak.exp
            -Wl,-force_symbols_weak_list,$lists/weak.exp)
        $clang -dynamiclib -nostdlib -isysroot $sdk -install_name /usr/lib/lib${name%:*}.dylib -compatibility_version 1 \
            -current_version 1 "${inputs[@]}" -L$1 -L$sdk/usr/local/lib -lSystem -lCrashReporterClient -o $1/lib${name%:*}.dylib
    done
}

# objc [options...] links libobjc, which libSystem's parts use although it uses libSystem itself
objc() {
    echo "Linking objc"
    $clang -dynamiclib -nostdlib -isysroot $sdk -install_name /usr/lib/libobjc.A.dylib -compatibility_version 1 \
        -current_version 228 -L$sdk/usr/local/lib $(find $cmake/CMakeFiles/objc_objects.dir -name '*.o') "$@" -lCrashReporterClient \
        -Wl,-unexported_symbols_list,/build/src/objc4/unexported_symbols -Wl,-sectalign,__DATA,__objc_data,0x1000 \
        -o $sdk/usr/lib/libobjc.A.dylib
    ln -sfn libobjc.A.dylib $sdk/usr/lib/libobjc.dylib
}

crash_reporter=CR_LDFLAGS=-lCrashReporterClient
system_c() { project_library Libc libsystem_c.dylib system_c; }

all_libraries() {
    # xcbuild does not see the setting for x86_64 that adds the first versions of select and pselect.
    project_library xnu/libsyscall Libsyscall_dynamic system_kernel \
        GCC_PREPROCESSOR_DEFINITIONS='CF_OPEN_SOURCE CF_EXCLUDE_CSTD_HEADERS DEBUG _FORTIFY_SOURCE=0 SYSCALL_PRE1050'
    project_library libpthread libsystem_pthread system_pthread $crash_reporter
    project_library libmalloc libsystem_malloc system_malloc $crash_reporter LIBFEATUREFLAGS_LDFLAGS=
    project_library Libc libsystem_darwin.dylib system_darwin
    project_library Libc libsystem_collections system_collections
    project_library libclosure Blocks-dynamic system_blocks
    project_library Libinfo Libinfo system_info LIBFEATUREFLAGS_LDFLAGS=
    # xcbuild does not know the way in which this project refers to its settings.
    project_library Libnotify libnotify system_notify -xcconfig xcodeconfig/libnotify.xcconfig
    project_library syslog libsystem_asl system_asl
    project_library copyfile copyfile copyfile
    project_library removefile removefile removefile
    library compiler_rt -Wl,-force_load,$llvm/libbuiltins.a -Wl,-alias,____chkstk_darwin,___chkstk_darwin
    library unwind -Wl,-force_load,$llvm/libunwind.a
    library system_m -Wl,-force_load,$cmake/openlibm/libopenlibm.a -Wl,-unexported_symbol,'_openlibm_*'
    library system_platform -Wl,-alias_list,/build/src/libplatform/xcodeconfig/libplatform.aliases
    # Each of its classes has to come right before the functions of the same kind of object.
    library dispatch -Wl,-order_file,/build/src/libdispatch/xcodeconfig/libdispatch.order \
        -Wl,-alias_list,/build/src/libdispatch/xcodeconfig/libdispatch.aliases
    library dyld -Wl,-no_inits,-data_const,-dead_strip,-fixup_chains -Wl,-unexported_symbol,'__ZNSt3*' \
        -Wl,-load_hidden,$llvm/libc++abi.a -Wl,-load_hidden,$llvm/libc++.a
    for name in commonCrypto corecrypto macho system_configuration system_dnssd system_sandbox xpc; do
        library $name
    done
    library system_coreservices -Wl,-alias,_sysdir_start_search_path_enumeration,_NSStartSearchPathEnumeration \
        -Wl,-alias,_sysdir_get_next_search_path_enumeration,_NSGetNextSearchPathEnumeration
    # PureDarwin writes the names of these functions as they are in C, with one underscore too many.
    library system_trace -Wl,-alias,___os_signpost_emit_with_name_impl,__os_signpost_emit_with_name_impl
}

# The first round links every library without the others, for the second one to link with.
/opt/toolchain/bin/clang -nostdlib -dynamiclib -install_name /usr/lib/system/libsystem_kernel.dylib -x c /dev/null \
    -o $obj/empty.dylib
output=$libraries
export CANOPY_LD=$root/packages/libsystem/ld
cxx $sdk/usr/lib
objc
system_c
all_libraries

# libsystem_c has the public names of libplatform's string functions, which it lacks after the first round.
unset CANOPY_LD
rm -rf $dst
mkdir -p $dst/{dev,usr/lib/system}
output=$dst/usr/lib/system
system_c
cp $output/libsystem_c.dylib $libraries/
all_libraries
cp $output/*.dylib $libraries/

project Libsystem System
cp $obj/Libsystem/out/libSystem.B.dylib $dst/usr/lib/
(cd /build/src/Libsystem && PLATFORM_NAME=macosx xcodescripts/create_dylib_symlinks.sh $dst build normal)

cxx $dst/usr/lib
ln -s libc++.1.dylib $dst/usr/lib/libc++.dylib
cp -a $dst/usr/lib/lib* $sdk/usr/lib/
objc -lc++ -lc++abi -lSystem
cp -a $sdk/usr/lib/libobjc.* $dst/usr/lib/
# Linux and the BSDs have some of libSystem's functions in librt, so many projects link with it.
ln -sfn libSystem.dylib $sdk/usr/lib/librt.dylib
cp -r $llvm/../include/c++ $sdk/usr/include/

# dyld, which has everything it uses inside. The variables in _libc_funcptr.o are also in Libc's part.
project libpthread "libpthread dyld"
project Libc libc_dyld
project libclosure Blocks-staticlib GCC_PREPROCESSOR_DEFINITIONS="HAVE_OBJC=0 HAVE_UNWIND=1"
cp $obj/libsyscall/out/libsystem_kernel.a $obj/libkernel_dyld.a
llvm-ar d $obj/libkernel_dyld.a _libc_funcptr.o
$clang -isysroot $sdk -nostdlib -e __dyld_start -Wl,-dylinker,-dylinker_install_name,/usr/lib/dyld \
    -Wl,-exported_symbol,__dyld_start,-exported_symbol,_lldb_image_notifier,-exported_symbol,_dyld_all_image_infos \
    -Wl,-no_inits,-fixup_chains,-data_const,-dead_strip $(find $cmake/CMakeFiles/dylinker_objects.dir -name '*.o') \
    $cmake/lib{platform_static,corecrypto_static,CrashReporterClient}.a $obj/libkernel_dyld.a \
    $obj/libsyscall/sym/syscalls.a $obj/libpthread/out/libpthread_dyld.a $obj/Libc/out/libc_dyld.a \
    $obj/libclosure/out/libblocks.a $llvm/lib{c++abi,c++,builtins}.a -o $dst/usr/lib/dyld
