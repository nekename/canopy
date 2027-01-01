# FreeBSD's drivers for Wi-Fi cards, of which the newer ones are Linux's, on the layers in PureDarwin, which include
# net80211.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

set(LINUX_WIFI /build/src/freebsd/sys/contrib/dev)
set(PUREDARWIN_WIRELESS ${PUREDARWIN_KEXTS}/Wireless)

foreach(name
    iwl-dbg-tlv iwl-drv iwl-debug iwl-devtrace iwl-io iwl-nvm-parse iwl-nvm-utils iwl-trans iwl-phy-db iwl-utils
    cfg/22000 cfg/7000 cfg/8000 cfg/9000 cfg/ax210 cfg/bz cfg/sc cfg/dr
    cfg/rf-fm cfg/rf-gf cfg/rf-hr cfg/rf-jf cfg/rf-pe cfg/rf-wh
    fw/dbg fw/dump fw/img fw/init fw/notif-wait fw/paging fw/pnvm fw/regulatory fw/rs fw/smem
    pcie/ctxt-info-v2 pcie/ctxt-info pcie/drv pcie/utils
    pcie/gen1_2/rx pcie/gen1_2/trans-gen2 pcie/gen1_2/trans pcie/gen1_2/tx-gen2 pcie/gen1_2/tx
    mvm/binding mvm/coex mvm/ftm-initiator mvm/ftm-responder mvm/fw mvm/link mvm/mac-ctxt mvm/mac80211
    mvm/mld-key mvm/mld-mac mvm/mld-mac80211 mvm/mld-sta mvm/nvm mvm/offloading mvm/ops mvm/phy-ctxt mvm/power
    mvm/ptp mvm/quota mvm/rfi mvm/rs-fw mvm/rs mvm/rx mvm/rxmq mvm/scan mvm/sf mvm/sta mvm/tdls mvm/time-event
    mvm/time-sync mvm/tt mvm/tx mvm/utils
    mld/agg mld/ap mld/coex mld/ftm-initiator mld/fw mld/iface mld/key mld/link mld/low_latency mld/mac80211
    mld/mcc mld/mld mld/mlo mld/nan mld/notif mld/phy mld/power mld/ptp mld/regulatory mld/roc mld/rx mld/scan
    mld/session-protect mld/sta mld/stats mld/thermal mld/time_sync mld/tlc mld/tx)
    list(APPEND IWLWIFI ${LINUX_WIFI}/iwlwifi/${name}.c)
endforeach()
foreach(name
    main bf coex debug efuse fw mac mac80211 phy ps regd rx sar sec tx util pci
    rtw8723x rtw8723d rtw8723d_table rtw8821c rtw8821c_table rtw8822b rtw8822b_table rtw8822c rtw8822c_table
    rtw8723de rtw8821ce rtw8822be rtw8822ce)
    list(APPEND RTW88 ${LINUX_WIFI}/rtw88/${name}.c)
endforeach()
foreach(name
    core chan mac80211 mac mac_be phy phy_be fw cam efuse efuse_be regd sar coex ps ser util debug acpi pci pci_be
    rtw8851b rtw8851b_rfk rtw8851b_rfk_table rtw8851b_table rtw8852a rtw8852a_rfk rtw8852a_rfk_table rtw8852a_table
    rtw8852b_common rtw8852b rtw8852b_rfk rtw8852b_rfk_table rtw8852b_table
    rtw8852bt rtw8852bt_rfk rtw8852bt_rfk_table rtw8852c rtw8852c_rfk rtw8852c_rfk_table rtw8852c_table
    rtw8922a rtw8922a_rfk rtw8851be rtw8852ae rtw8852be rtw8852bte rtw8852ce rtw8922ae)
    list(APPEND RTW89 ${LINUX_WIFI}/rtw89/${name}.c)
endforeach()
set_property(SOURCE ${IWLWIFI} PROPERTY COMPILE_DEFINITIONS KBUILD_MODNAME="iwlwifi" LINUXKPI_WANT_LINUX_ACPI
    CONFIG_IWLDVM=0 CONFIG_IWLMVM=1 CONFIG_IWLMLD=1 CONFIG_IWLWIFI_DEBUG=1 CONFIG_IWLWIFI_DEVICE_TRACING=1)
set_property(SOURCE ${IWLWIFI} PROPERTY COMPILE_OPTIONS
    -include ${PUREDARWIN_WIRELESS}/PDFBSDiwlwifi/pd_iwlwifi_pre.h -I${LINUX_WIFI}/iwlwifi)
set_property(SOURCE ${RTW88} PROPERTY COMPILE_DEFINITIONS KBUILD_MODNAME="rtw88" CONFIG_RTW88_DEBUG)
set_property(SOURCE ${RTW89} PROPERTY COMPILE_DEFINITIONS KBUILD_MODNAME="rtw89" LINUXKPI_WANT_LINUX_ACPI
    CONFIG_RTW89_DEBUGMSG)

add_fbsdkpi_driver(FreeBSDWireless
    SHARED LINUXKPI
    CLASS FreeBSDWirelessController
    BUNDLE_IDENTIFIER org.canopy.driver.FreeBSDWireless
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/drivers.c ${PUREDARWIN_WIRELESS}/PDFBSDiwlwifi/pd_crc32.c
        ${IWLWIFI} ${RTW88} ${RTW89}
    XNU_SOURCES ${FBSDKPI_DIR}/xnu/PDFBSDEthernet.cpp ${CMAKE_CURRENT_SOURCE_DIR}/Controller.cpp)
target_compile_definitions(FreeBSDWireless.kext PRIVATE PDFBSD_BASE=WirelessController)
target_compile_options(FreeBSDWireless.kext PRIVATE
    "$<$<COMPILE_LANGUAGE:CXX>:SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/Controller.h>")
