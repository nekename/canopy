# A driver for the display as the firmware set it up.
include(/build/src/fbsdkpi/fbsdkpi.cmake)
include(${FBSDKPI_DIR}/drm/drm.cmake)

set(NAMES ${FBSDKPI_NAMES} ${FBSDKPI_LKPI_NAMES} ${FBSDKPI_DRM_NAMES})
pd_drm_layout(${PD_DRMKMOD_DIR} DRM_INCLUDES DRM_DEFINITIONS DRM_OPTIONS)
pd_drm_core_includes(${PD_DRMKMOD_DIR} DRM_CORE_INCLUDES)

_fbsdkpi_objects(FirmwareDisplay_linux
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/driver.c
        ${CMAKE_CURRENT_SOURCE_DIR}/../shmem/shmem.c
        ${FBSDKPI_DIR}/drm/src/pd_amdgpu_fb.c
    INCLUDES
        ${CMAKE_CURRENT_SOURCE_DIR}/../shmem
        ${DRM_INCLUDES}
        ${FBSDKPI_LKPI_INCLUDES}
        ${DRM_CORE_INCLUDES}
    DEFINITIONS FBSD_DRIVER=1 _XOPEN_SOURCE ${DRM_DEFINITIONS} PD_DRM_FB_DRIVER_BUFFERS
        KBUILD_MODNAME=\"firmware\" LINUXKPI_PARAM_PREFIX=firmware_
    OPTIONS ${NAMES} ${FBSDKPI_LKPI_OPTIONS} ${DRM_OPTIONS})

add_fbsdkpi_driver(FirmwareDisplay
    SHARED
    LINUXKPI_DRM
    CLASS FirmwareDisplay
    BUNDLE_IDENTIFIER org.canopy.driver.FirmwareDisplay
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/glue.c
    LKPI_INCLUDES ${DRM_INCLUDES}
    LKPI_DEFINITIONS ${DRM_DEFINITIONS} KBUILD_MODNAME=\"linuxkpi\"
    LKPI_OPTIONS ${DRM_OPTIONS}
    OBJECTS FirmwareDisplay_linux
    XNU_SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/screen.cpp
        ${FBSDKPI_DIR}/xnu/PDDRMDevice.cpp
        ${FBSDKPI_DIR}/xnu/PDDRMFramebuffer.cpp)
target_compile_definitions(FirmwareDisplay.kext PRIVATE PDDRM_NO_FIRMWARE PDDRMFramebuffer=FirmwareDisplayFramebuffer)
target_include_directories(FirmwareDisplay.kext PRIVATE ${FBSDKPI_DIR}/drm/include)
