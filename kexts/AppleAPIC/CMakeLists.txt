set(source /build/src/AppleAPIC)

add_kext_bundle(AppleAPIC INFO_PLIST ${source}/Info-AppleAPIC.plist
    BUNDLE_IDENTIFIER com.apple.driver.AppleAPIC BUNDLE_VERSION 1.4)
target_sources(AppleAPIC PRIVATE ${source}/AppleAPIC.cpp)
install(TARGETS AppleAPIC DESTINATION System/Library/Extensions)
