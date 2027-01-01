cmake_minimum_required(VERSION 3.25)
project(canopy-kexts C CXX)

set(UPSTREAM ${CMAKE_CURRENT_SOURCE_DIR}/../../upstream)
set(FRAMEWORKS /build/dst/System/Library/Frameworks)

# PureDarwin's kext functions, with the variables that its top-level project sets.
set(PUREDARWIN_SOURCE_DIR ${UPSTREAM}/PureDarwin)
set(PUREDARWIN_ARCH x86_64)
set(CMAKE_MACOSX_MIN_VERSION 26.5)
set(NATIVE_LD64_EXECUTABLE /opt/toolchain/bin/ld)
include(${PUREDARWIN_SOURCE_DIR}/cmake/crosscompile.cmake)
include(${PUREDARWIN_SOURCE_DIR}/cmake/kext.cmake)
include(${PUREDARWIN_SOURCE_DIR}/cmake/iig.cmake)

# The header targets they refer to, pointing at Canopy's kernel build.
add_library(AvailabilityHeaders INTERFACE)
target_include_directories(AvailabilityHeaders INTERFACE
    /build/sdk/usr/include /build/sdk/usr/local/include ${CMAKE_CURRENT_SOURCE_DIR}/include)
add_library(xnu_kernel_headers INTERFACE)
target_include_directories(xnu_kernel_headers INTERFACE ${FRAMEWORKS}/Kernel.framework/Headers)
add_library(xnu_kernel_private_headers INTERFACE)
target_include_directories(xnu_kernel_private_headers INTERFACE
    /build/sdk/usr/include /build/sdk/usr/local/include
    ${FRAMEWORKS}/Kernel.framework/PrivateHeaders ${CMAKE_CURRENT_SOURCE_DIR}/../kernel/include
    ${UPSTREAM}/xnu/EXTERNAL_HEADERS)

add_compile_definitions(XNU_PLATFORM_MacOSX=1)
# Linux and FreeBSD rely on -fwrapv and -fno-strict-aliasing, and Linux also on -fno-delete-null-pointer-checks.
add_compile_options(-mkernel -O2 -fwrapv -fno-strict-aliasing -fno-delete-null-pointer-checks -fdefine-target-os-macros -include ${CMAKE_CURRENT_SOURCE_DIR}/../kernel/apple-builtins.h
    "$<$<COMPILE_LANGUAGE:C,CXX>:SHELL:-mllvm -disable-atexit-based-global-dtor-lowering>")
link_directories(${CMAKE_BINARY_DIR})

# The start and stop routines of every extension
add_darwin_static_library(libkmod)
set_property(TARGET libkmod PROPERTY OUTPUT_NAME kmod)
target_sources(libkmod PRIVATE ${UPSTREAM}/xnu/libkern/kmod/c_start.c ${UPSTREAM}/xnu/libkern/kmod/c_stop.c)
target_link_libraries(libkmod PRIVATE xnu_kernel_headers AvailabilityHeaders)

include(${UPSTREAM}/corecrypto/pd/kext.cmake)

set(PD_DRMKMOD_DIR /build/src/drm-kmod)
set(PUREDARWIN_KEXTS ${PUREDARWIN_SOURCE_DIR}/src/Kernel/Extensions)
add_subdirectory(/build/src/amfi amfi)
add_subdirectory(pthread)
add_subdirectory(IOACPIFamily)
add_subdirectory(${PUREDARWIN_KEXTS}/Bus/PDSPIFamily PDSPIFamily)
add_subdirectory(${PUREDARWIN_KEXTS}/Platform/PDACPIPlatform PDACPIPlatform)
# Without the list of the firmware's tables
target_compile_definitions(PDACPIPlatform PRIVATE UACPI_DEFAULT_LOG_LEVEL=UACPI_LOG_WARN)
add_subdirectory(AppleAPIC)
add_subdirectory(IOPCIFamily)
add_subdirectory(AppleI386PCI)
add_subdirectory(IOStorageFamily)
add_subdirectory(IONetworkingFamily)
add_subdirectory(FreeBSDKPI)
add_subdirectory(PDLinuxKPI)
add_subdirectory(Graphics)
add_subdirectory(FreeBSDNetwork)
add_subdirectory(FreeBSDWireless)
add_subdirectory(FreeBSDPeripherals)
add_subdirectory(openzfs)
add_subdirectory(msdosfs)
add_subdirectory(/build/src/PDEventFD PDEventFD)

# The FreeBSD layer would otherwise find XNU's own, older copies of these headers.
foreach(kext PDFreeBSDKPI.kext PDLinuxKPI.kext PDDRM.kext PDDRMi915.kext PDDRMamdgpu.kext PDDRMradeon.kext
    PDDRMnouveau.kext FirmwareDisplay.kext VirtIOGPU.kext FreeBSDNetwork.kext FreeBSDWireless.kext FreeBSDPeripherals.kext)
    target_include_directories(${kext} BEFORE PRIVATE /build/sdk/usr/include)
endforeach()
