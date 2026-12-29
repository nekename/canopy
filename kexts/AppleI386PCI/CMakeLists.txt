set(source /build/src/AppleI386PCI)

add_kext_bundle(AppleI386PCI INFO_PLIST Info.plist
    BUNDLE_IDENTIFIER com.apple.driver.AppleI386PCI BUNDLE_VERSION 1.4)
target_sources(AppleI386PCI PRIVATE ${source}/AppleI386PCI.cpp)
target_link_libraries(AppleI386PCI PRIVATE IOPCIFamilyHeaders)
install(TARGETS AppleI386PCI DESTINATION System/Library/Extensions)
