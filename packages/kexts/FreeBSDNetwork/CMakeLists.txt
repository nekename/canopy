# FreeBSD's Ethernet drivers on the FreeBSD compatibility layer in PureDarwin, whose class presents them to I/O Kit.
include(/build/src/fbsdkpi/fbsdkpi.cmake)

set(FREEBSD /build/src/freebsd/sys)
set(LAYER ${FBSDKPI_DIR}/haiku/freebsd_network)
set(PUREDARWIN_NETWORK ${PUREDARWIN_KEXTS}/Network)

# Headers that FreeBSD generates from the kernel's configuration, where all of these options are off, and others of
# which the drivers need nothing beyond what compat/freebsd.h has.
foreach(header opt_bce opt_ddb opt_device_polling opt_inet opt_inet6 opt_ixl opt_rss machine/_inttypes machine/param
    machine/sdt_machdep net/netmap net/rss_config netinet/in_rss netinet/sctp netinet/tcp_lro
    netinet6/ip6_var dev/netmap/netmap_kern)
    file(CONFIGURE OUTPUT ${CMAKE_CURRENT_BINARY_DIR}/include/${header}.h CONTENT "")
endforeach()

# Drivers and transceivers of a single file
foreach(name ae age alc ale bce bfe bge dc et fxp jme msk nfe nge re rl sge sis sk ste stge vge vr xl)
    list(APPEND SINGLE ${FREEBSD}/dev/${name}/if_${name}.c)
endforeach()
foreach(name acphy amphy atphy axphy bmtphy brgphy ciphy e1000phy gentbi icsphy ip1000phy jmphy lxtphy nsgphy nsphy
    nsphyter pnaphy qsphy rdcphy rgephy rlphy rlswitch smcphy tdkphy truephy xmphy)
    list(APPEND SINGLE ${FREEBSD}/dev/mii/${name}.c)
endforeach()

# virtio is built as in FreeBSDPeripherals, whose disks use it too.
set(PERIPHERALS ${CMAKE_CURRENT_SOURCE_DIR}/../FreeBSDPeripherals)
_fbsdkpi_objects(FreeBSDNetwork_virtio
    SOURCES
        ${PERIPHERALS}/kernel.c
        ${FREEBSD}/dev/virtio/virtio.c
        ${FREEBSD}/dev/virtio/virtio_bus_if.c
        ${FREEBSD}/dev/virtio/virtio_if.c
        ${FREEBSD}/dev/virtio/virtqueue.c
        ${FREEBSD}/dev/virtio/network/if_vtnet.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_if.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_legacy.c
        ${FREEBSD}/dev/virtio/pci/virtio_pci_modern.c
        ${FREEBSD}/kern/subr_sglist.c
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/virtio ${PERIPHERALS}/compat ${CMAKE_CURRENT_BINARY_DIR}/include
    DEFINITIONS FBSD_DRIVER=1 _XOPEN_SOURCE
    OPTIONS
        $<TARGET_PROPERTY:FreeBSDNetwork_record,COMPILE_OPTIONS>
        "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/virtio/freebsd.h"
        "SHELL:-iquote ${FREEBSD}/dev/virtio"
        "SHELL:-iquote ${FREEBSD}/dev/virtio/pci"
        "SHELL:-idirafter ${FREEBSD}"
        "SHELL:-idirafter ${FREEBSD}/.."
        -Werror=implicit-function-declaration)

add_fbsdkpi_driver(FreeBSDNetwork
    IFLIB
    OBJECTS FreeBSDNetwork_virtio
    SHARED
    CLASS FreeBSDNetworkController
    BUNDLE_IDENTIFIER org.canopy.driver.FreeBSDNetwork
    INFO_PLIST ${CMAKE_CURRENT_SOURCE_DIR}/Info.plist
    INCLUDES ${CMAKE_CURRENT_SOURCE_DIR}/compat ${CMAKE_CURRENT_BINARY_DIR}/include ${LAYER}/dev/mii
        ${FREEBSD}/dev/mii ${PUREDARWIN_NETWORK}
    SOURCES
        ${CMAKE_CURRENT_SOURCE_DIR}/drivers.c
        ${SINGLE}
        ${LAYER}/miibus.c
        ${LAYER}/dev/mii/mii.c
        ${LAYER}/dev/mii/mii_physubr.c
        ${LAYER}/dev/mii/ukphy.c
        ${LAYER}/dev/mii/ukphy_subr.c
        ${FREEBSD}/dev/aq/aq2_fw.c
        ${FREEBSD}/dev/aq/aq_dbg.c
        ${FREEBSD}/dev/aq/aq_fw.c
        ${FREEBSD}/dev/aq/aq_fw1x.c
        ${FREEBSD}/dev/aq/aq_fw2x.c
        ${FREEBSD}/dev/aq/aq_hw.c
        ${FREEBSD}/dev/aq/aq_hw_llh.c
        ${FREEBSD}/dev/aq/aq_irq.c
        ${FREEBSD}/dev/aq/aq_main.c
        ${FREEBSD}/dev/aq/aq_media.c
        ${FREEBSD}/dev/aq/aq_ring.c
        ${FREEBSD}/dev/e1000/e1000_80003es2lan.c
        ${FREEBSD}/dev/e1000/e1000_82540.c
        ${FREEBSD}/dev/e1000/e1000_82541.c
        ${FREEBSD}/dev/e1000/e1000_82542.c
        ${FREEBSD}/dev/e1000/e1000_82543.c
        ${FREEBSD}/dev/e1000/e1000_82571.c
        ${FREEBSD}/dev/e1000/e1000_82575.c
        ${FREEBSD}/dev/e1000/e1000_api.c
        ${FREEBSD}/dev/e1000/e1000_base.c
        ${FREEBSD}/dev/e1000/e1000_i210.c
        ${FREEBSD}/dev/e1000/e1000_ich8lan.c
        ${FREEBSD}/dev/e1000/e1000_mac.c
        ${FREEBSD}/dev/e1000/e1000_manage.c
        ${FREEBSD}/dev/e1000/e1000_mbx.c
        ${FREEBSD}/dev/e1000/e1000_nvm.c
        ${FREEBSD}/dev/e1000/e1000_osdep.c
        ${FREEBSD}/dev/e1000/e1000_phy.c
        ${FREEBSD}/dev/e1000/e1000_vf.c
        ${FREEBSD}/dev/e1000/em_txrx.c
        ${FREEBSD}/dev/e1000/if_em.c
        ${FREEBSD}/dev/e1000/if_igbv.c
        ${FREEBSD}/dev/e1000/igb_txrx.c
        ${FREEBSD}/dev/igc/if_igc.c
        ${FREEBSD}/dev/igc/igc_api.c
        ${FREEBSD}/dev/igc/igc_base.c
        ${FREEBSD}/dev/igc/igc_i225.c
        ${FREEBSD}/dev/igc/igc_mac.c
        ${FREEBSD}/dev/igc/igc_nvm.c
        ${FREEBSD}/dev/igc/igc_phy.c
        ${FREEBSD}/dev/igc/igc_txrx.c
        ${FREEBSD}/dev/ixgbe/if_bypass.c
        ${FREEBSD}/dev/ixgbe/if_fdir.c
        ${FREEBSD}/dev/ixgbe/if_ix.c
        ${FREEBSD}/dev/ixgbe/if_sriov.c
        ${FREEBSD}/dev/ixgbe/ix_txrx.c
        ${FREEBSD}/dev/ixgbe/ixgbe_82598.c
        ${FREEBSD}/dev/ixgbe/ixgbe_82599.c
        ${FREEBSD}/dev/ixgbe/ixgbe_api.c
        ${FREEBSD}/dev/ixgbe/ixgbe_common.c
        ${FREEBSD}/dev/ixgbe/ixgbe_dcb.c
        ${FREEBSD}/dev/ixgbe/ixgbe_dcb_82598.c
        ${FREEBSD}/dev/ixgbe/ixgbe_dcb_82599.c
        ${FREEBSD}/dev/ixgbe/ixgbe_e610.c
        ${FREEBSD}/dev/ixgbe/ixgbe_fw_logging.c
        ${FREEBSD}/dev/ixgbe/ixgbe_mbx.c
        ${FREEBSD}/dev/ixgbe/ixgbe_osdep.c
        ${FREEBSD}/dev/ixgbe/ixgbe_phy.c
        ${FREEBSD}/dev/ixgbe/ixgbe_vf.c
        ${FREEBSD}/dev/ixgbe/ixgbe_x540.c
        ${FREEBSD}/dev/ixgbe/ixgbe_x550.c
        ${FREEBSD}/dev/ixl/i40e_adminq.c
        ${FREEBSD}/dev/ixl/i40e_common.c
        ${FREEBSD}/dev/ixl/i40e_dcb.c
        ${FREEBSD}/dev/ixl/i40e_hmc.c
        ${FREEBSD}/dev/ixl/i40e_lan_hmc.c
        ${FREEBSD}/dev/ixl/i40e_nvm.c
        ${FREEBSD}/dev/ixl/i40e_osdep.c
        ${FREEBSD}/dev/ixl/if_ixl.c
        ${FREEBSD}/dev/ixl/ixl_pf_i2c.c
        ${FREEBSD}/dev/ixl/ixl_pf_iflib.c
        ${FREEBSD}/dev/ixl/ixl_pf_main.c
        ${FREEBSD}/dev/ixl/ixl_pf_qmgr.c
        ${FREEBSD}/dev/ixl/ixl_txrx.c
        ${FREEBSD}/dev/dc/dcphy.c
        ${FREEBSD}/dev/dc/pnphy.c
        ${FREEBSD}/dev/fxp/inphy.c
        ${FREEBSD}/dev/le/am7990.c
        ${FREEBSD}/dev/le/am79900.c
        ${FREEBSD}/dev/le/if_le_pci.c
        ${FREEBSD}/dev/le/lance.c
        ${FREEBSD}/dev/mii/mii_bitbang.c
        ${FREEBSD}/dev/rge/if_rge.c
        ${FREEBSD}/dev/rge/if_rge_hw.c
        ${FREEBSD}/dev/rge/if_rge_stats.c
        ${FREEBSD}/dev/rge/if_rge_sysctl.c
        ${FREEBSD}/dev/vmware/vmxnet3/if_vmx.c
        ${FREEBSD}/dev/xl/xlphy.c)

target_compile_options(FreeBSDNetwork_driver PRIVATE
    "SHELL:-include ${CMAKE_CURRENT_SOURCE_DIR}/compat/freebsd.h"
    "SHELL:-idirafter ${FREEBSD}")
# They have a variable of the same name as the layer's macro.
set_property(SOURCE ${FREEBSD}/dev/e1000/if_em.c ${FREEBSD}/dev/rl/if_rl.c PROPERTY COMPILE_DEFINITIONS NETWORK_NO_TICKS)
