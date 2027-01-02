# PureDarwin's ACPI driver, with OpenBSD's drivers for the GPIO controllers of Intel's chipsets, through which touchpads
# interrupt the processor
set(openbsd /build/fetch/openbsd/sys/dev/acpi)
set(source /build/src/PDACPIPlatform)

add_subdirectory(${source} PDACPIPlatform)
# Without the list of the firmware's tables
target_compile_definitions(PDACPIPlatform PRIVATE UACPI_DEFAULT_LOG_LEVEL=UACPI_LOG_WARN)

# openbsd.h has all that they need of these.
foreach(header sys/param sys/malloc sys/systm dev/acpi/acpireg dev/acpi/acpivar dev/acpi/acpidev dev/acpi/amltypes dev/acpi/dsdt)
    file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/openbsd/${header}.h CONTENT "")
endforeach()
add_library(openbsd_gpio OBJECT
    ${openbsd}/aplgpio.c
    ${openbsd}/bytgpio.c
    ${openbsd}/chvgpio.c
    ${openbsd}/glkgpio.c
    ${openbsd}/pchgpio.c)
target_include_directories(openbsd_gpio PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/openbsd)
target_compile_options(openbsd_gpio PRIVATE -ffreestanding "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/openbsd.h")

target_sources(PDACPIPlatform PRIVATE OpenBSDGPIO.cpp $<TARGET_OBJECTS:openbsd_gpio>)
target_include_directories(PDACPIPlatform PRIVATE ${source} ${CMAKE_CURRENT_SOURCE_DIR})
