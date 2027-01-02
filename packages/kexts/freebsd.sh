#!/bin/bash
# Fetches the parts of FreeBSD's kernel that the extensions use, and those of its tools and libraries that packages use,
# into /build/src/freebsd. Runs in the container.
set -euo pipefail

root=/canopy
src=/build/src/freebsd

# The submodule only records the commit. It is never checked out, as most of FreeBSD is not needed.
commit=$(git -c safe.directory=$root -C $root rev-parse :upstream/freebsd)
url=$(git config -f $root/.gitmodules submodule.upstream/freebsd.url)
version="$commit $(cat "$0" $root/patches/freebsd/sys/*.patch | sha256sum)"
[ "$(cat $src/version 2> /dev/null)" = "$version" ] && exit

rm -rf $src
git init -q $src
git -C $src remote add origin "$url"
git -C $src sparse-checkout set sys/cam \
    sys/dev/{aac,aacraid,ahci,atkbdc,ciss,evdev,hid,ichiic,iicbus,kbd,mfi,mmc,mpi3mr,mpr,mps,mpt,mrsas,mvs,nvd,nvme,sdhci,siis,smartpqi,sound,sym,usb,virtio,vmware/pvscsi} \
    sys/dev/{ae,age,alc,ale,aq,bce,bfe,bge,dc,e1000,et,fxp,igc,ixgbe,ixl,jme,le,mii,msk,nfe,nge,re,rge,rl,sge,sis,sk,ste,stge,vge,virtio,vmware/vmxnet3,vr,xl} \
    sys/contrib/dev/{iwlwifi,rtw88,rtw89} sys/contrib/libnv sys/geom sys/isa sys/kern sys/libkern sys/net sys/netgraph/bluetooth/include sys/sys sys/tools contrib/{libxo,mandoc,wpa} lib/{libc/net,libusb,libutil,libxo} \
    usr.bin/mandoc usr.sbin/{bluetooth/{iwmbtfw,rtlbtfw},pw,services_mkdb,usbconfig}
git -C $src fetch -q --depth 1 --filter=blob:none origin "$commit"
git -C $src checkout -q FETCH_HEAD
for patch in $root/patches/freebsd/sys/*.patch; do
    patch -d $src -p1 --no-backup-if-mismatch -s < "$patch"
done
# FreeBSD's build also generates these: the functions through which drivers call each other's methods.
for interface in $src/sys/{isa/isa_if,dev/{hid/hid_if,iicbus/iicbus_if,mmc/{mmcbr_if,mmcbus_if},mvs/mvs_if,sdhci/sdhci_if,sound/{midi/{mpu_if,mpufoi_if},pci/hda/hdac_if,pcm/{ac97_if,channel_if,feeder_if,mixer_if}},usb/usb_if,virtio/{virtio_if,virtio_bus_if,pci/virtio_pci_if}}}.m; do
    (cd "$(dirname "$interface")" && awk -f $src/sys/tools/makeobjops.awk "$interface" -h &&
        awk -f $src/sys/tools/makeobjops.awk "$interface" -c)
    # The layer finds methods by number.
    sed -i -E 's/^\t0, \{ &(.*)_desc,/\tID_\1, { \&\1_desc,/' "${interface%.m}.c"
    sed -nE 's/^extern struct kobjop_desc (.*)_desc;/ID_\1,/p' "${interface%.m}.h" >> $src/method_ids.h
done
# Those of sound's objects, which are not devices, are found in another way.
(cd $src/sys/dev/sound && sed -i 's/KOBJOPLOOKUP(((kobj_t)\([a-z]*\))->ops/OBJECTOPLOOKUP(\1/' midi/*_if.h pcm/*_if.h
    for table in feeder_eq_mkfilter:feeder_eq_gen feeder_rate_mkfilter:feeder_rate_gen snd_fxdiv_gen:snd_fxdiv_gen; do
        awk -f $src/sys/tools/sound/${table%:*}.awk -- > pcm/${table#*:}.h
    done)
# The names and numbers of network transceivers and USB devices
(cd $src/sys/dev/mii && awk -f $src/sys/tools/miidevs2h.awk miidevs)
(cd $src/sys/dev/usb && awk -f $src/sys/tools/usbdevs2h.awk usbdevs -h && awk -f $src/sys/tools/usbdevs2h.awk usbdevs -d)
echo "$version" > $src/version
