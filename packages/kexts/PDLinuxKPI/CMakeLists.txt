# The Linux kernel interfaces that the graphics drivers share: FreeBSD's LinuxKPI on the FreeBSD layer.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

add_fbsdkpi_lkpi_library(PDLinuxKPI
    BUNDLE_IDENTIFIER org.puredarwin.kpi.linux
    INFO_PLIST ${PUREDARWIN_KEXTS}/Compat/PDLinuxKPI/Info.plist)
