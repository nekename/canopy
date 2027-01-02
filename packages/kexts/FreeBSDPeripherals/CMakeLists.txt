# FreeBSD's drivers for storage, USB and its network adapters, input devices and sound cards, on the FreeBSD compatibility layer in PureDarwin.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

set(FREEBSD /build/src/freebsd/sys)

# The layer has USB headers of its own, for network drivers on another USB stack. Search FreeBSD's first.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/dev)
file(CREATE_LINK ${FREEBSD}/dev/usb ${CMAKE_CURRENT_BINARY_DIR}/include/dev/usb SYMBOLIC)
# FreeBSD generates this from the kernel's configuration.
file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/include/opt_platform.h CONTENT "")
# compat/i2c.h has what the I2C drivers need of these.
foreach(header bus_if device_if pci_if opt_acpi contrib/dev/acpica/include/acpi contrib/dev/acpica/include/accommon dev/acpica/acpivar)
    file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/include/${header}.h CONTENT "")
endforeach()

# Network adapters on USB, and the transceivers that they may have
foreach(name aue axe axge cdce cdceem cue ipheth kue mos muge rue smsc udav ure urndis)
    list(APPEND NETWORK ${FREEBSD}/dev/usb/net/if_${name}.c)
endforeach()
foreach(name acphy amphy atphy axphy bmtphy brgphy ciphy e1000phy gentbi icsphy ip1000phy jmphy lxtphy nsgphy nsphy
    nsphyter pnaphy qsphy rdcphy rgephy rlphy rlswitch smcphy smscphy tdkphy truephy xmphy)
    list(APPEND NETWORK ${FREEBSD}/dev/mii/${name}.c)
endforeach()
foreach(name miibus dev/mii/mii dev/mii/mii_physubr dev/mii/ukphy dev/mii/ukphy_subr)
    list(APPEND NETWORK ${FBSDKPI_DIR}/haiku/freebsd_network/${name}.c)
endforeach()
list(APPEND NETWORK
    ${CMAKE_CURRENT_SOURCE_DIR}/network.c
    ${FREEBSD}/dev/usb/net/ruephy.c
    ${FREEBSD}/dev/usb/net/usb_ethernet.c
    ${FREEBSD}/dev/usb/usb_busdma.c)

add_fbsdkpi_driver(FreeBSDPeripherals
    SHARED
    CLASS FreeBSDUSBNetworkController # the layer's class for network interfaces
    BUNDLE_IDENTIFIER org.canopy.driver.FreeBSDPeripherals
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/compat ${CMAKE_CURRENT_BINARY_DIR}/include ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS NVME_USE_NVD=1
    XNU_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/FreeBSDPeripherals.cpp
        ${CMAKE_CURRENT_SOURCE_DIR}/nodes.cpp
        ${FBSDKPI_DIR}/xnu/PDFBSDEthernet.cpp
    SOURCES
        ${NETWORK}
        ${CMAKE_CURRENT_SOURCE_DIR}/console.c
        ${CMAKE_CURRENT_SOURCE_DIR}/disk.c
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers.c
        ${CMAKE_CURRENT_SOURCE_DIR}/i2c.c
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel.c
        ${CMAKE_CURRENT_SOURCE_DIR}/nodes.c
        ${CMAKE_CURRENT_SOURCE_DIR}/ps2.c
        ${CMAKE_CURRENT_SOURCE_DIR}/sound.c
        ${CMAKE_CURRENT_SOURCE_DIR}/vhid.c
        ${FREEBSD}/cam/cam.c
        ${FREEBSD}/cam/cam_iosched.c
        ${FREEBSD}/cam/cam_periph.c
        ${FREEBSD}/cam/cam_queue.c
        ${FREEBSD}/cam/cam_sim.c
        ${FREEBSD}/cam/cam_xpt.c
        ${FREEBSD}/cam/ata/ata_all.c
        ${FREEBSD}/cam/ata/ata_da.c
        ${FREEBSD}/cam/ata/ata_pmp.c
        ${FREEBSD}/cam/ata/ata_xpt.c
        ${FREEBSD}/cam/nvme/nvme_all.c
        ${FREEBSD}/cam/scsi/scsi_all.c
        ${FREEBSD}/cam/scsi/scsi_cd.c
        ${FREEBSD}/cam/scsi/scsi_da.c
        ${FREEBSD}/cam/scsi/scsi_xpt.c
        ${FREEBSD}/cam/scsi/smp_all.c
        ${FREEBSD}/contrib/libnv/cnvlist.c
        ${FREEBSD}/contrib/libnv/dnvlist.c
        ${FREEBSD}/contrib/libnv/nvlist.c
        ${FREEBSD}/contrib/libnv/bsd_nvpair.c
        ${FREEBSD}/kern/kern_sema.c
        ${FREEBSD}/kern/subr_clock.c
        ${FREEBSD}/kern/subr_disk.c
        ${FREEBSD}/kern/subr_eventhandler.c
        ${FREEBSD}/kern/subr_sglist.c
        ${FREEBSD}/libkern/bsearch.c
        ${FREEBSD}/libkern/strcasestr.c
        ${FREEBSD}/libkern/strspn.c
        ${FREEBSD}/libkern/strstr.c
        ${FREEBSD}/dev/aac/aac.c
        ${FREEBSD}/dev/aac/aac_cam.c
        ${FREEBSD}/dev/aac/aac_disk.c
        ${FREEBSD}/dev/aac/aac_pci.c
        ${FREEBSD}/dev/aacraid/aacraid.c
        ${FREEBSD}/dev/aacraid/aacraid_cam.c
        ${FREEBSD}/dev/aacraid/aacraid_pci.c
        ${FREEBSD}/dev/ahci/ahci.c
        ${FREEBSD}/dev/ahci/ahci_pci.c
        ${FREEBSD}/dev/atkbdc/atkbd.c
        ${FREEBSD}/dev/atkbdc/atkbd_atkbdc.c
        ${FREEBSD}/dev/atkbdc/atkbdc.c
        ${FREEBSD}/dev/atkbdc/psm.c
        ${FREEBSD}/dev/ciss/ciss.c
        ${FREEBSD}/dev/evdev/cdev.c
        ${FREEBSD}/dev/evdev/evdev.c
        ${FREEBSD}/dev/evdev/evdev_mt.c
        ${FREEBSD}/dev/evdev/evdev_utils.c
        ${FREEBSD}/dev/evdev/uinput.c
        ${FREEBSD}/dev/hid/bcm5974.c
        ${FREEBSD}/dev/hid/hconf.c
        ${FREEBSD}/dev/hid/hcons.c
        ${FREEBSD}/dev/hid/hgame.c
        ${FREEBSD}/dev/hid/hid.c
        ${FREEBSD}/dev/hid/hid_if.c
        ${FREEBSD}/dev/hid/hidbus.c
        ${FREEBSD}/dev/hid/hidmap.c
        ${FREEBSD}/dev/hid/hidquirk.c
        ${FREEBSD}/dev/hid/hidraw.c
        ${FREEBSD}/dev/hid/hkbd.c
        ${FREEBSD}/dev/hid/hms.c
        ${FREEBSD}/dev/hid/hmt.c
        ${FREEBSD}/dev/hid/hpen.c
        ${FREEBSD}/dev/hid/hsctrl.c
        ${FREEBSD}/dev/hid/ietp.c
        ${FREEBSD}/dev/hid/ps4dshock.c
        ${FREEBSD}/dev/hid/ps5dsense.c
        ${FREEBSD}/dev/hid/u2f.c
        ${FREEBSD}/dev/hid/xb360gp.c
        ${FREEBSD}/dev/ichiic/ig4_acpi.c
        ${FREEBSD}/dev/ichiic/ig4_iic.c
        ${FREEBSD}/dev/ichiic/ig4_pci.c
        ${FREEBSD}/dev/iicbus/iicbus_if.c
        ${FREEBSD}/dev/iicbus/iichid.c
        ${FREEBSD}/dev/iicbus/iiconf.c
        ${FREEBSD}/dev/kbd/kbd.c
        ${FREEBSD}/dev/mfi/mfi.c
        ${FREEBSD}/dev/mfi/mfi_cam.c
        ${FREEBSD}/dev/mfi/mfi_debug.c
        ${FREEBSD}/dev/mfi/mfi_disk.c
        ${FREEBSD}/dev/mfi/mfi_pci.c
        ${FREEBSD}/dev/mfi/mfi_syspd.c
        ${FREEBSD}/dev/mfi/mfi_tbolt.c
        ${FREEBSD}/dev/mmc/mmc.c
        ${FREEBSD}/dev/mmc/mmc_subr.c
        ${FREEBSD}/dev/mmc/mmcbr_if.c
        ${FREEBSD}/dev/mmc/mmcbus_if.c
        ${FREEBSD}/dev/mmc/mmcsd.c
        ${FREEBSD}/dev/mpi3mr/mpi3mr.c
        ${FREEBSD}/dev/mpi3mr/mpi3mr_app.c
        ${FREEBSD}/dev/mpi3mr/mpi3mr_cam.c
        ${FREEBSD}/dev/mpi3mr/mpi3mr_pci.c
        ${FREEBSD}/dev/mpr/mpr.c
        ${FREEBSD}/dev/mpr/mpr_config.c
        ${FREEBSD}/dev/mpr/mpr_mapping.c
        ${FREEBSD}/dev/mpr/mpr_pci.c
        ${FREEBSD}/dev/mpr/mpr_sas.c
        ${FREEBSD}/dev/mpr/mpr_sas_lsi.c
        ${FREEBSD}/dev/mpr/mpr_table.c
        ${FREEBSD}/dev/mpr/mpr_user.c
        ${FREEBSD}/dev/mps/mps.c
        ${FREEBSD}/dev/mps/mps_config.c
        ${FREEBSD}/dev/mps/mps_mapping.c
        ${FREEBSD}/dev/mps/mps_pci.c
        ${FREEBSD}/dev/mps/mps_sas.c
        ${FREEBSD}/dev/mps/mps_sas_lsi.c
        ${FREEBSD}/dev/mps/mps_table.c
        ${FREEBSD}/dev/mps/mps_user.c
        ${FREEBSD}/dev/mpt/mpt.c
        ${FREEBSD}/dev/mpt/mpt_cam.c
        ${FREEBSD}/dev/mpt/mpt_debug.c
        ${FREEBSD}/dev/mpt/mpt_pci.c
        ${FREEBSD}/dev/mpt/mpt_raid.c
        ${FREEBSD}/dev/mrsas/mrsas.c
        ${FREEBSD}/dev/mrsas/mrsas_cam.c
        ${FREEBSD}/dev/mrsas/mrsas_fp.c
        ${FREEBSD}/dev/mrsas/mrsas_ioctl.c
        ${FREEBSD}/dev/mvs/mvs.c
        ${FREEBSD}/dev/mvs/mvs_if.c
        ${FREEBSD}/dev/mvs/mvs_pci.c
        ${FREEBSD}/dev/nvd/nvd.c
        ${FREEBSD}/dev/nvme/nvme.c
        ${FREEBSD}/dev/nvme/nvme_ctrlr.c
        ${FREEBSD}/dev/nvme/nvme_ctrlr_cmd.c
        ${FREEBSD}/dev/nvme/nvme_ns.c
        ${FREEBSD}/dev/nvme/nvme_ns_cmd.c
        ${FREEBSD}/dev/nvme/nvme_pci.c
        ${FREEBSD}/dev/nvme/nvme_qpair.c
        ${FREEBSD}/dev/nvme/nvme_sysctl.c
        ${FREEBSD}/dev/nvme/nvme_util.c
        ${FREEBSD}/dev/sdhci/sdhci.c
        ${FREEBSD}/dev/sdhci/sdhci_if.c
        ${FREEBSD}/dev/sdhci/sdhci_pci.c
        ${FREEBSD}/dev/siis/siis.c
        ${FREEBSD}/dev/smartpqi/smartpqi_cam.c
        ${FREEBSD}/dev/smartpqi/smartpqi_cmd.c
        ${FREEBSD}/dev/smartpqi/smartpqi_discovery.c
        ${FREEBSD}/dev/smartpqi/smartpqi_event.c
        ${FREEBSD}/dev/smartpqi/smartpqi_features.c
        ${FREEBSD}/dev/smartpqi/smartpqi_helper.c
        ${FREEBSD}/dev/smartpqi/smartpqi_init.c
        ${FREEBSD}/dev/smartpqi/smartpqi_intr.c
        ${FREEBSD}/dev/smartpqi/smartpqi_ioctl.c
        ${FREEBSD}/dev/smartpqi/smartpqi_main.c
        ${FREEBSD}/dev/smartpqi/smartpqi_mem.c
        ${FREEBSD}/dev/smartpqi/smartpqi_misc.c
        ${FREEBSD}/dev/smartpqi/smartpqi_queue.c
        ${FREEBSD}/dev/smartpqi/smartpqi_request.c
        ${FREEBSD}/dev/smartpqi/smartpqi_response.c
        ${FREEBSD}/dev/smartpqi/smartpqi_sis.c
        ${FREEBSD}/dev/smartpqi/smartpqi_tag.c
        ${FREEBSD}/dev/sound/midi/midi.c
        ${FREEBSD}/dev/sound/midi/mpu401.c
        ${FREEBSD}/dev/sound/midi/mpu_if.c
        ${FREEBSD}/dev/sound/midi/mpufoi_if.c
        ${FREEBSD}/dev/sound/pci/als4000.c
        ${FREEBSD}/dev/sound/pci/atiixp.c
        ${FREEBSD}/dev/sound/pci/cmi.c
        ${FREEBSD}/dev/sound/pci/cs4281.c
        ${FREEBSD}/dev/sound/pci/csa.c
        ${FREEBSD}/dev/sound/pci/csapcm.c
        ${FREEBSD}/dev/sound/pci/emu10k1.c
        ${FREEBSD}/dev/sound/pci/emu10kx-pcm.c
        ${FREEBSD}/dev/sound/pci/emu10kx.c
        ${FREEBSD}/dev/sound/pci/envy24.c
        ${FREEBSD}/dev/sound/pci/envy24ht.c
        ${FREEBSD}/dev/sound/pci/es137x.c
        ${FREEBSD}/dev/sound/pci/fm801.c
        ${FREEBSD}/dev/sound/pci/hda/hdaa.c
        ${FREEBSD}/dev/sound/pci/hda/hdaa_patches.c
        ${FREEBSD}/dev/sound/pci/hda/hdac.c
        ${FREEBSD}/dev/sound/pci/hda/hdac_if.c
        ${FREEBSD}/dev/sound/pci/hda/hdacc.c
        ${FREEBSD}/dev/sound/pci/hdsp-pcm.c
        ${FREEBSD}/dev/sound/pci/hdsp.c
        ${FREEBSD}/dev/sound/pci/hdspe-pcm.c
        ${FREEBSD}/dev/sound/pci/hdspe.c
        ${FREEBSD}/dev/sound/pci/ich.c
        ${FREEBSD}/dev/sound/pci/maestro3.c
        ${FREEBSD}/dev/sound/pci/neomagic.c
        ${FREEBSD}/dev/sound/pci/solo.c
        ${FREEBSD}/dev/sound/pci/spicds.c
        ${FREEBSD}/dev/sound/pci/t4dwave.c
        ${FREEBSD}/dev/sound/pci/via8233.c
        ${FREEBSD}/dev/sound/pci/via82c686.c
        ${FREEBSD}/dev/sound/pci/vibes.c
        ${FREEBSD}/dev/sound/pcm/ac97.c
        ${FREEBSD}/dev/sound/pcm/ac97_if.c
        ${FREEBSD}/dev/sound/pcm/buffer.c
        ${FREEBSD}/dev/sound/pcm/channel.c
        ${FREEBSD}/dev/sound/pcm/channel_if.c
        ${FREEBSD}/dev/sound/pcm/dsp.c
        ${FREEBSD}/dev/sound/pcm/feeder.c
        ${FREEBSD}/dev/sound/pcm/feeder_chain.c
        ${FREEBSD}/dev/sound/pcm/feeder_eq.c
        ${FREEBSD}/dev/sound/pcm/feeder_format.c
        ${FREEBSD}/dev/sound/pcm/feeder_if.c
        ${FREEBSD}/dev/sound/pcm/feeder_matrix.c
        ${FREEBSD}/dev/sound/pcm/feeder_mixer.c
        ${FREEBSD}/dev/sound/pcm/feeder_rate.c
        ${FREEBSD}/dev/sound/pcm/feeder_volume.c
        ${FREEBSD}/dev/sound/pcm/mixer.c
        ${FREEBSD}/dev/sound/pcm/mixer_if.c
        ${FREEBSD}/dev/sound/pcm/sound.c
        ${FREEBSD}/dev/sound/pcm/vchan.c
        ${FREEBSD}/dev/sound/sndstat.c
        ${FREEBSD}/dev/sound/usb/uaudio.c
        ${FREEBSD}/dev/sound/usb/uaudio_pcm.c
        ${FREEBSD}/dev/sym/sym_hipd.c
        ${FREEBSD}/dev/usb/usb_core.c
        ${FREEBSD}/dev/usb/usb_debug.c
        ${FREEBSD}/dev/usb/usb_dev.c
        ${FREEBSD}/dev/usb/usb_device.c
        ${FREEBSD}/dev/usb/usb_dynamic.c
        ${FREEBSD}/dev/usb/usb_error.c
        ${FREEBSD}/dev/usb/usb_generic.c
        ${FREEBSD}/dev/usb/usb_handle_request.c
        ${FREEBSD}/dev/usb/usb_hid.c
        ${FREEBSD}/dev/usb/usb_hub.c
        ${FREEBSD}/dev/usb/usb_if.c
        ${FREEBSD}/dev/usb/usb_lookup.c
        ${FREEBSD}/dev/usb/usb_mbuf.c
        ${FREEBSD}/dev/usb/usb_msctest.c
        ${FREEBSD}/dev/usb/usb_parse.c
        ${FREEBSD}/dev/usb/usb_process.c
        ${FREEBSD}/dev/usb/usb_request.c
        ${FREEBSD}/dev/usb/usb_transfer.c
        ${FREEBSD}/dev/usb/usb_util.c
        ${FREEBSD}/dev/usb/controller/ehci.c
        ${FREEBSD}/dev/usb/controller/ehci_pci.c
        ${FREEBSD}/dev/usb/controller/ohci.c
        ${FREEBSD}/dev/usb/controller/ohci_pci.c
        ${FREEBSD}/dev/usb/controller/uhci.c
        ${FREEBSD}/dev/usb/controller/uhci_pci.c
        ${FREEBSD}/dev/usb/controller/usb_controller.c
        ${FREEBSD}/dev/usb/controller/xhci.c
        ${FREEBSD}/dev/usb/controller/xhci_pci.c
        ${FREEBSD}/dev/usb/input/usbhid.c
        ${FREEBSD}/dev/usb/quirk/usb_quirk.c
        ${FREEBSD}/dev/usb/storage/umass.c
        ${FREEBSD}/dev/virtio/virtio.c
        ${FREEBSD}/dev/virtio/virtio_bus_if.c
        ${FREEBSD}/dev/virtio/virtio_if.c
        ${FREEBSD}/dev/virtio/virtqueue.c
        ${FREEBSD}/dev/virtio/block/virtio_blk.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_if.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_legacy.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_modern.c
        ${FREEBSD}/dev/virtio/scsi/virtio_scsi.c
        ${FREEBSD}/dev/vmware/pvscsi/pvscsi.c)

target_compile_options(FreeBSDPeripherals_driver PRIVATE
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/freebsd.h"
    "SHELL:-iquote ${FREEBSD}/dev/nvme"
    "SHELL:-iquote ${FREEBSD}/dev/virtio"
    "SHELL:-iquote ${FREEBSD}/dev/virtio/pci"
    "SHELL:-iquote ${FREEBSD}/dev/mmc"
    "SHELL:-iquote ${FREEBSD}/dev/mvs"
    "SHELL:-iquote ${FREEBSD}/dev/sdhci"
    "SHELL:-iquote ${FREEBSD}/dev/sound/midi"
    "SHELL:-iquote ${FREEBSD}/dev/sound/pci/hda"
    "SHELL:-idirafter ${FREEBSD}/dev/sound/pcm"
    "SHELL:-iquote ${FREEBSD}/dev/usb"
    "SHELL:-idirafter ${FREEBSD}"
    "SHELL:-idirafter ${FREEBSD}/.."
    "SHELL:-idirafter ${FBSDKPI_DIR}/pd/fbsd-extra"
    "SHELL:-iquote ${FREEBSD}/dev/hid"
    "SHELL:-iquote ${FREEBSD}/dev/iicbus"
    -Werror=implicit-function-declaration)
# Has keyboards tell console.c about themselves.
set_property(SOURCE ${FREEBSD}/dev/atkbdc/atkbd.c ${FREEBSD}/dev/hid/hkbd.c APPEND PROPERTY COMPILE_DEFINITIONS KBD_INSTALL_CDEV)
set_property(SOURCE ${FREEBSD}/dev/evdev/evdev.c APPEND PROPERTY
    COMPILE_OPTIONS -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/evdev-sysctl.h)
set_property(SOURCE ${FREEBSD}/dev/hid/ietp.c ${FREEBSD}/dev/ichiic/ig4_acpi.c ${FREEBSD}/dev/ichiic/ig4_iic.c
    ${FREEBSD}/dev/ichiic/ig4_pci.c ${FREEBSD}/dev/iicbus/iichid.c ${FREEBSD}/dev/iicbus/iiconf.c APPEND PROPERTY COMPILE_OPTIONS -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/i2c.h)
set_property(SOURCE ${NETWORK} APPEND PROPERTY COMPILE_OPTIONS
    -DNETWORK -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/network.h -iquote ${FREEBSD}/dev/mii)
set_property(SOURCE ${FREEBSD}/dev/usb/net/usb_ethernet.c APPEND PROPERTY
    COMPILE_OPTIONS -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/usb_ethernet.h)
get_target_property(sources FreeBSDPeripherals_driver SOURCES)
list(FILTER sources INCLUDE REGEX "/sound|/libnv/")
set_property(SOURCE ${sources} APPEND PROPERTY COMPILE_OPTIONS -include ${CMAKE_CURRENT_SOURCE_DIR}/compat/sound.h)
target_compile_definitions(FreeBSDPeripherals.kext PRIVATE PDFBSD_INTERFACE)
target_include_directories(FreeBSDPeripherals.kext PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreeBSDPeripherals.kext PRIVATE IOStorageFamilyHeaders)
