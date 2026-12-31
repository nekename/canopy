#!/bin/bash
# Builds LLVM's C++ library, unwinder and compiler runtime for Darwin. Called by build.sh.
set -euo pipefail

root=/canopy
src=/build/src/llvm
obj=/build/obj/libsystem/llvm
tools=/opt/toolchain/bin

# Only the commit is recorded, as with FreeBSD (see packages/kexts/freebsd.sh).
commit=$(git -c safe.directory=$root -C $root rev-parse :upstream/llvm)
url=$(git config -f $root/.gitmodules submodule.upstream/llvm.url)
version="$commit $(cat "$0" $root/patches/llvm/*.patch | sha256sum)"
if [ "$(cat $src/version 2> /dev/null)" != "$version" ]; then
    rm -rf $src $obj
    git init -q $src
    git -C $src remote add origin "$url"
    git -C $src sparse-checkout set runtimes cmake libcxx libcxxabi libunwind compiler-rt llvm/cmake \
        llvm/utils/llvm-lit libc third-party
    git -C $src fetch -q --depth 1 --filter=blob:none origin "$commit"
    git -C $src checkout -q FETCH_HEAD
    for patch in $root/patches/llvm/*.patch; do
        patch -d $src -p1 --no-backup-if-mismatch -s < "$patch"
    done
    echo "$version" > $src/version
fi

flags=(-G Ninja -DCMAKE_BUILD_TYPE=MinSizeRel -DCMAKE_TRY_COMPILE_TARGET_TYPE=STATIC_LIBRARY
    -DCMAKE_SYSTEM_NAME=Darwin -DCMAKE_SYSTEM_PROCESSOR=x86_64 -DCMAKE_OSX_ARCHITECTURES=x86_64
    -DCMAKE_OSX_SYSROOT=/build/obj/libsystem/sdk -DCMAKE_OSX_DEPLOYMENT_TARGET=26.5
    -DCMAKE_C_COMPILER=$tools/clang -DCMAKE_CXX_COMPILER=$tools/clang++ -DCMAKE_ASM_COMPILER=$tools/clang
    -DCMAKE_AR=/usr/bin/llvm-ar -DCMAKE_RANLIB=/usr/bin/llvm-ranlib -DCMAKE_LIBTOOL=$tools/libtool
    -DCMAKE_INSTALL_NAME_TOOL=$tools/install_name_tool -DCMAKE_C_FLAGS=-w -DCMAKE_CXX_FLAGS=-w)
cmake -S $src/runtimes -B $obj/runtimes "${flags[@]}" -DCMAKE_INSTALL_PREFIX=$obj/install \
    -DLLVM_ENABLE_RUNTIMES="libcxx;libcxxabi;libunwind" -DLLVM_INCLUDE_TESTS=OFF \
    -DLIBCXX_ENABLE_SHARED=OFF -DLIBCXXABI_ENABLE_SHARED=OFF -DLIBUNWIND_ENABLE_SHARED=OFF \
    -DLIBCXX_INCLUDE_TESTS=OFF -DLIBCXX_INCLUDE_BENCHMARKS=OFF -DLIBCXXABI_INCLUDE_TESTS=OFF -DLIBUNWIND_INCLUDE_TESTS=OFF
ninja -C $obj/runtimes install
cmake -S $src/compiler-rt/lib/builtins -B $obj/builtins "${flags[@]}" -DCOMPILER_RT_ENABLE_IOS=OFF
ninja -C $obj/builtins clang_rt.builtins_x86_64_osx
find $obj/builtins -name libclang_rt.builtins_x86_64_osx.a -exec cp {} $obj/install/lib/libbuiltins.a ';'
