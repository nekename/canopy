# Linux's virtio-gpu driver on FreeBSD's virtio bus.
include(/build/src/fbsdkpi/fbsdkpi.cmake)
include(${FBSDKPI_DIR}/drm/drm.cmake)

set(FREEBSD /build/src/freebsd/sys)
set(PERIPHERALS ${CMAKE_CURRENT_SOURCE_DIR}/../../FreeBSDPeripherals)
set(NAMES ${FBSDKPI_NAMES} ${FBSDKPI_LKPI_NAMES} ${FBSDKPI_DRM_NAMES})
pd_drm_layout(${PD_DRMKMOD_DIR} DRM_INCLUDES DRM_DEFINITIONS DRM_OPTIONS)
pd_drm_core_includes(${PD_DRMKMOD_DIR} DRM_CORE_INCLUDES)

foreach(name display drv fence gem ioctl kms object plane prime submit vq)
    list(APPEND LINUX_SOURCES ${PD_DRMKMOD_DIR}/drivers/gpu/drm/virtio/virtgpu_${name}.c)
endforeach()
_fbsdkpi_objects(VirtIOGPU_linux
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/virtio.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../shmem/shmem.c
        ${FBSDKPI_DIR}/drm/src/pd_amdgpu_fb.c
        ${LINUX_SOURCES}
    INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}
        ${CMAKE_CURRENT_SOURCE_DIR}/../shmem
        ${DRM_INCLUDES}
        ${FBSDKPI_LKPI_INCLUDES}
        ${DRM_CORE_INCLUDES}
        ${PD_DRMKMOD_DIR}/drivers/gpu/drm/virtio
    DEFINITIONS FBSD_DRIVER=1 _XOPEN_SOURCE ${DRM_DEFINITIONS} CONFIG_DRM_VIRTIO_GPU_KMS PD_DRM_FB_DRIVER_BUFFERS
        KBUILD_MODNAME=\"virtio_gpu\" LINUXKPI_PARAM_PREFIX=virtio_gpu_
    OPTIONS
        ${NAMES}
        ${FBSDKPI_LKPI_OPTIONS}
        ${DRM_OPTIONS}
        "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/linux.h")

# virtio is built as in FreeBSDPeripherals.
_fbsdkpi_objects(VirtIOGPU_freebsd
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/bus.c
        ${PERIPHERALS}/kernel.c
        ${FREEBSD}/dev/virtio/virtio.c
        ${FREEBSD}/dev/virtio/virtio_bus_if.c
        ${FREEBSD}/dev/virtio/virtio_if.c
        ${FREEBSD}/dev/virtio/virtqueue.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_if.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_modern.c
        ${FREEBSD}/kern/subr_sglist.c
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR} ${PERIPHERALS}/compat
    DEFINITIONS FBSD_DRIVER=1 _XOPEN_SOURCE
    OPTIONS
        ${NAMES}
        "SHELL:-include ${PERIPHERALS}/compat/freebsd.h"
        "SHELL:-iquote ${FREEBSD}/dev/virtio"
        "SHELL:-iquote ${FREEBSD}/dev/virtio/pci"
        "SHELL:-idirafter ${FREEBSD}"
        "SHELL:-idirafter ${FREEBSD}/.."
        -Werror=implicit-function-declaration)

add_fbsdkpi_driver(VirtIOGPU
    SHARED
    LINUXKPI_DRM
    CLASS VirtIOGPU
    BUNDLE_IDENTIFIER org.canopy.driver.VirtIOGPU
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    LKPI_INCLUDES ${DRM_INCLUDES}
    LKPI_DEFINITIONS ${DRM_DEFINITIONS} KBUILD_MODNAME=\"linuxkpi\"
    LKPI_OPTIONS ${DRM_OPTIONS}
    OBJECTS VirtIOGPU_linux VirtIOGPU_freebsd
    XNU_SOURCES ${FBSDKPI_DIR}/xnu/PDDRMDevice.cpp ${FBSDKPI_DIR}/xnu/PDDRMFramebuffer.cpp)
target_compile_definitions(VirtIOGPU.kext PRIVATE PDDRM_NO_FIRMWARE PDDRMFramebuffer=VirtIOGPUFramebuffer)
target_include_directories(VirtIOGPU.kext PRIVATE ${FBSDKPI_DIR}/drm/include)
