# The FreeBSD kernel interfaces that the ported drivers share: Haiku's compatibility layer on PureDarwin's
# glue for XNU.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

add_fbsdkpi_library(PDFreeBSDKPI
    BUNDLE_IDENTIFIER org.puredarwin.kpi.freebsd
    INFO_PLIST ${PUREDARWIN_SOURCE_DIR}/src/Kernel/Extensions/Compat/PDFreeBSDKPI/Info.plist)
