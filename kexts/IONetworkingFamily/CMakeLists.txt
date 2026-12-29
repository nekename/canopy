set(source /build/src/IONetworkingFamily)

# Its headers are included as <IOKit/network/...>, which Xcode's install step normally arranges.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit)
file(CREATE_LINK ${source} ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit/network SYMBOLIC)

file(READ ${source}/Info.plist plist)
string(REPLACE "$(PRODUCT_BUNDLE_IDENTIFIER)" com.apple.iokit.IONetworkingFamily plist "${plist}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Info.plist "${plist}")

# PureDarwin's FreeBSD layer refers to the target by this name.
add_kext_bundle(IONetworkingFamily.kext KERNEL_PRIVATE INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    BUNDLE_IDENTIFIER com.apple.iokit.IONetworkingFamily BUNDLE_VERSION 3.4)
set_property(TARGET IONetworkingFamily.kext PROPERTY OUTPUT_NAME IONetworkingFamily)
file(GLOB sources ${source}/*.cpp)
target_sources(IONetworkingFamily.kext PRIVATE ${sources})
target_include_directories(IONetworkingFamily.kext PRIVATE ${source} ${CMAKE_CURRENT_BINARY_DIR}/include)
target_compile_definitions(IONetworkingFamily.kext PRIVATE __PRIVATE_SPI__)
target_compile_options(IONetworkingFamily.kext PRIVATE
    "SHELL:-include ${UPSTREAM}/xnu/bsd/net/if_private.h"
    "SHELL:-include ${UPSTREAM}/xnu/bsd/sys/sockio_private.h")
set_property(TARGET IONetworkingFamily.kext PROPERTY CXX_STANDARD 17)
install(TARGETS IONetworkingFamily.kext DESTINATION System/Library/Extensions)
