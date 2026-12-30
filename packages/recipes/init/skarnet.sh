# Builds one of skarnet.org's projects, which link with each other statically. For the script of a recipe.
rsync -a --delete "${COOKBOOK_SOURCE}/" ./
unset CFLAGS CPPFLAGS LDFLAGS
usr=${COOKBOOK_SYSROOT}/usr
flags=(--prefix=/usr --sysconfdir=/etc --disable-shared --with-sysdeps="$usr/lib/skalibs/sysdeps"
    --with-include="$usr/include" --with-lib="$usr/lib")
[ "${TARGET}" = "${COOKBOOK_HOST_TARGET}" ] || flags+=(--target=x86_64-apple-darwin --with-sysdep-devurandom=yes
    --with-sysdep-procselfexe=none --with-sysdep-posixspawnearlyreturn=no --with-sysdep-selectinfinite=no)
# Without these, it adds the name of the target to those of the tools.
tools=(CC="${CC}" AR="${AR}" RANLIB="${RANLIB}" STRIP="${STRIP}")
./configure "${flags[@]}" "${tools[@]}"
make "${tools[@]}" -j "${COOKBOOK_MAKE_JOBS}"
make "${tools[@]}" install DESTDIR="${COOKBOOK_STAGE}"
