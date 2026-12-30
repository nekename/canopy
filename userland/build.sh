#!/bin/bash
# Builds the shell and the basic utilities into /build/userland. Runs in the container, after CoreFoundation.
set -euo pipefail

root=/canopy
obj=/build/obj/userland
dst=/build/userland
sdk=/build/obj/libsystem/sdk
tools=/opt/toolchain/bin
export CANOPY_SDK=$sdk CANOPY_CFLAGS="-isysroot $sdk"

rm -rf $dst
mkdir -p $obj $dst/{usr/{bin,lib,share},var/empty}
mkdir -m 700 $dst/var/root
ln -s usr/bin $dst/bin
cp -a $root/userland/root/. $dst/
chmod 600 $dst/etc/master.passwd

# configure <project> <options...> configures and builds a project that uses autoconf
configure() {
    local project=$1
    echo "Building $project"
    $root/patches/apply.sh $project
    mkdir -p $obj/$project
    (cd $obj/$project && { [ -e Makefile ] || /build/src/$project/configure --prefix=/usr --build="$(uname -m)-linux-gnu" \
        --host=x86_64-apple-darwin25 CC=$tools/clang AR=llvm-ar RANLIB=llvm-ranlib "${@:2}"; } &&
        make -j"$(nproc)") > $obj/$project.log 2>&1 ||
        { grep -m 10 -A 5 'error:\|\*\*\*\|Undefined' $obj/$project.log || tail -n 30 $obj/$project.log; exit 1; }
}

# The build machine's tic compiles the terminal database.
configure ncurses --with-shared --without-normal --without-debug --without-ada --without-cxx --without-cxx-binding \
    --without-manpages --without-tests --enable-widec --enable-mixed-case --with-build-cc=gcc --with-tic-path=/usr/bin/tic \
    --with-infocmp-path=/usr/bin/infocmp --with-default-terminfo-dir=/usr/share/terminfo --disable-stripping
rm -rf $obj/ncurses/root
make -C $obj/ncurses install DESTDIR=$obj/ncurses/root > $obj/ncurses-install.log 2>&1 ||
    { tail -n 30 $obj/ncurses-install.log; exit 1; }
cp -a $obj/ncurses/root/usr/{bin,lib,share} $dst/usr/
rm $dst/usr/bin/ncursesw6-config
cp -a $obj/ncurses/root/usr/{include,lib} $sdk/usr/

configure bash --disable-nls --without-bash-malloc --with-curses CC_FOR_BUILD=gcc bash_cv_termcap_lib=libncursesw \
    bash_cv_job_control_missing=present bash_cv_sys_named_pipes=present bash_cv_getcwd_malloc=yes bash_cv_dev_fd=standard \
    bash_cv_dev_stdin=present bash_cv_func_sigsetjmp=present bash_cv_func_strcoll_broken=no bash_cv_wcwidth_broken=no \
    bash_cv_must_reinstall_sighandlers=no bash_cv_wexitstatus_offset=8 bash_cv_printf_a_format=yes TERMCAP_LIB=-lncursesw
install $obj/bash/bash $dst/usr/bin/
ln -s bash $dst/usr/bin/sh

# uutils. Cargo keeps the crates that it downloads in the build volume.
export CARGO_HOME=/build/cargo CARGO_BUILD_TARGET=x86_64-apple-darwin MACOSX_DEPLOYMENT_TARGET=26.5 SDKROOT=$sdk
export CARGO_TARGET_X86_64_APPLE_DARWIN_LINKER=$tools/clang CC_x86_64_apple_darwin=$tools/clang AR_x86_64_apple_darwin=llvm-ar
# cargo_build <project> <options...>
cargo_build() {
    echo "Building $1"
    $root/patches/apply.sh $1
    (cd /build/src/$1 && CARGO_TARGET_DIR=$obj/$1 cargo build --locked --release "${@:2}") > $obj/$1.log 2>&1 ||
        { grep -m 10 -A 15 '^error' $obj/$1.log; exit 1; }
    out=$obj/$1/$CARGO_BUILD_TARGET/release
}
# coreutils uses the patched copy of ctrlc. Its makefile links the names of the utilities to the single program.
echo "Building coreutils"
$root/patches/apply.sh ctrlc
$root/patches/apply.sh coreutils
CARGO_TARGET_DIR=$obj/coreutils CARGOFLAGS=--locked make -C /build/src/coreutils install PROFILE=release MULTICALL=y \
    COMPLETIONS=n MANPAGES=n LN="ln -sf" PREFIX=/usr DESTDIR=$dst \
    BUILDDIR=$obj/coreutils/$CARGO_BUILD_TARGET/release > $obj/coreutils.log 2>&1 ||
    { grep -m 10 -A 15 '^error' $obj/coreutils.log || tail -n 30 $obj/coreutils.log; exit 1; }
cargo_build findutils
install $out/{find,xargs} $dst/usr/bin/
cargo_build diffutils
install $out/diffutils $dst/usr/bin/
ln -s diffutils $dst/usr/bin/diff
ln -s diffutils $dst/usr/bin/cmp
cargo_build sed
install $out/sed $dst/usr/bin/
cargo_build grep
install $out/grep $dst/usr/bin/
