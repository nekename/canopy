# FreeBSD's storage drivers, unmodified, on the FreeBSD compatibility layer in PureDarwin.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

set(FREEBSD /build/src/freebsd/sys)

add_fbsdkpi_driver(FreeBSDStorage
    SHARED
    CLASS FreeBSDStorageController
    BUNDLE_IDENTIFIER org.canopy.driver.FreeBSDStorage
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/compat ${CMAKE_CURRENT_SOURCE_DIR}
    DEFINITIONS NVME_USE_NVD=1
    XNU_SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/FreeBSDStorage.cpp
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/disk.c
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers.c
        ${CMAKE_CURRENT_SOURCE_DIR}/kernel.c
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
        ${FREEBSD}/cam/scsi/scsi_xpt.c
        ${FREEBSD}/cam/scsi/smp_all.c
        ${FREEBSD}/kern/subr_disk.c
        ${FREEBSD}/kern/subr_sglist.c
        ${FREEBSD}/libkern/bsearch.c
        ${FREEBSD}/libkern/strspn.c
        ${FREEBSD}/dev/ahci/ahci.c
        ${FREEBSD}/dev/ahci/ahci_pci.c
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
        ${FREEBSD}/dev/virtio/virtio.c
        ${FREEBSD}/dev/virtio/virtio_bus_if.c
        ${FREEBSD}/dev/virtio/virtio_if.c
        ${FREEBSD}/dev/virtio/virtqueue.c
        ${FREEBSD}/dev/virtio/block/virtio_blk.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_if.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_legacy.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_modern.c)

target_compile_options(FreeBSDStorage_driver PRIVATE
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/freebsd.h"
    "SHELL:-iquote ${FREEBSD}/dev/nvme"
    "SHELL:-iquote ${FREEBSD}/dev/virtio"
    "SHELL:-iquote ${FREEBSD}/dev/virtio/pci"
    "SHELL:-idirafter ${FREEBSD}"
    -Werror=implicit-function-declaration)
target_include_directories(FreeBSDStorage.kext PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreeBSDStorage.kext PRIVATE IOStorageFamilyHeaders)
