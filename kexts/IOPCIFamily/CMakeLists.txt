set(source /build/src/IOPCIFamily)

add_library(IOPCIFamilyHeaders INTERFACE)
target_include_directories(IOPCIFamilyHeaders INTERFACE ${source})

file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/PCIDriverKit)
iig(${source}/PCIDriverKit/IOPCIDevice.iig
    HEADER ${CMAKE_CURRENT_BINARY_DIR}/PCIDriverKit/IOPCIDevice.h
    IMPL ${CMAKE_CURRENT_BINARY_DIR}/IOPCIDevice.iig.cpp)

add_kext_bundle(IOPCIFamily KERNEL_PRIVATE INFO_PLIST ${source}/Info-IOPCIFamily.plist
    BUNDLE_IDENTIFIER com.apple.iokit.IOPCIFamily BUNDLE_VERSION 2.9)
target_sources(IOPCIFamily PRIVATE
    ${source}/AppleVTD.cpp
    ${source}/IOPCIBridge.cpp
    ${source}/IOPCIBridgeLegacy.cpp
    ${source}/IOPCIConfigurator.cpp
    ${source}/IOPCIDevice.cpp
    ${source}/IOPCIDeviceI386.cpp
    ${source}/IOPCIDeviceMappedIO.cpp
    ${source}/IOPCIMessagedInterruptController.cpp
    ${source}/IOPCIRange.cpp
    ${source}/IOPCITraceEventBuffer.cpp
    ${CMAKE_CURRENT_BINARY_DIR}/PCIDriverKit/IOPCIDevice.h
    ${CMAKE_CURRENT_BINARY_DIR}/IOPCIDevice.iig.cpp)
target_include_directories(IOPCIFamily PRIVATE ${CMAKE_CURRENT_BINARY_DIR}
    ${CMAKE_CURRENT_BINARY_DIR}/PCIDriverKit ${source}/PCIDriverKit)
target_link_libraries(IOPCIFamily PRIVATE IOPCIFamilyHeaders IOACPIFamilyHeaders)
set_property(TARGET IOPCIFamily PROPERTY CXX_STANDARD 17)
install(TARGETS IOPCIFamily DESTINATION System/Library/Extensions)
