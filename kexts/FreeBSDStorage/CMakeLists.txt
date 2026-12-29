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
        ${FREEBSD}/kern/subr_disk.c
        ${FREEBSD}/dev/nvd/nvd.c
        ${FREEBSD}/dev/nvme/nvme.c
        ${FREEBSD}/dev/nvme/nvme_ctrlr.c
        ${FREEBSD}/dev/nvme/nvme_ctrlr_cmd.c
        ${FREEBSD}/dev/nvme/nvme_ns.c
        ${FREEBSD}/dev/nvme/nvme_ns_cmd.c
        ${FREEBSD}/dev/nvme/nvme_pci.c
        ${FREEBSD}/dev/nvme/nvme_qpair.c
        ${FREEBSD}/dev/nvme/nvme_sysctl.c
        ${FREEBSD}/dev/nvme/nvme_util.c)

target_compile_options(FreeBSDStorage_driver PRIVATE
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/freebsd.h"
    "SHELL:-iquote ${FREEBSD}/dev/nvme"
    "SHELL:-idirafter ${FREEBSD}"
    -Werror=implicit-function-declaration)
target_include_directories(FreeBSDStorage.kext PRIVATE ${CMAKE_CURRENT_SOURCE_DIR})
target_link_libraries(FreeBSDStorage.kext PRIVATE IOStorageFamilyHeaders)
