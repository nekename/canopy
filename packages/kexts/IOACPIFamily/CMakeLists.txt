set(source ${UPSTREAM}/IOACPIFamily)

# Its headers are included as <IOKit/acpi/...>, which Xcode's install step normally arranges.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit)
file(CREATE_LINK ${source} ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit/acpi SYMBOLIC)
add_library(IOACPIFamilyHeaders INTERFACE)
target_include_directories(IOACPIFamilyHeaders INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/include)

add_kext_bundle(IOACPIFamily KERNEL_PRIVATE INFO_PLIST ${source}/Info-IOACPIFamily.plist
    BUNDLE_IDENTIFIER com.apple.iokit.IOACPIFamily BUNDLE_VERSION 1.3.0)
target_sources(IOACPIFamily PRIVATE ${source}/IOACPIPlatformDevice.cpp ${source}/IOACPIPlatformExpert.cpp)
target_link_libraries(IOACPIFamily PRIVATE IOACPIFamilyHeaders)
install(TARGETS IOACPIFamily DESTINATION System/Library/Extensions)
