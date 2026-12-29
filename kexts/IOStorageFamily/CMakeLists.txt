set(source ${UPSTREAM}/IOStorageFamily)

# Its headers are included as <IOKit/storage/...>, which Xcode's install step normally arranges.
file(MAKE_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit)
file(CREATE_LINK ${source} ${CMAKE_CURRENT_BINARY_DIR}/include/IOKit/storage SYMBOLIC)
add_library(IOStorageFamilyHeaders INTERFACE)
target_include_directories(IOStorageFamilyHeaders INTERFACE ${CMAKE_CURRENT_BINARY_DIR}/include)

iig(${source}/BlockStorageDeviceDriverKit/IOUserBlockStorageDevice.iig
    HEADER ${CMAKE_CURRENT_BINARY_DIR}/IOUserBlockStorageDevice.h
    IMPL ${CMAKE_CURRENT_BINARY_DIR}/IOUserBlockStorageDevice.iig.cpp)

# Xcode also runs the property list through the preprocessor. unifdef returns 1 if it changed something.
execute_process(COMMAND unifdef -x2 -DTARGET_OS_OSX=1 -o ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    ${source}/Info.plist COMMAND_ERROR_IS_FATAL ANY)
add_kext_bundle(IOStorageFamily KERNEL_PRIVATE INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    BUNDLE_IDENTIFIER com.apple.iokit.IOStorageFamily BUNDLE_VERSION 2.1)
file(GLOB sources ${source}/*.cpp)
target_sources(IOStorageFamily PRIVATE ${sources}
    ${CMAKE_CURRENT_BINARY_DIR}/IOUserBlockStorageDevice.h
    ${CMAKE_CURRENT_BINARY_DIR}/IOUserBlockStorageDevice.iig.cpp)
target_include_directories(IOStorageFamily PRIVATE
    ${CMAKE_CURRENT_BINARY_DIR} ${source} ${UPSTREAM}/xnu/iokit)
target_link_libraries(IOStorageFamily PRIVATE IOStorageFamilyHeaders)
set_property(TARGET IOStorageFamily PROPERTY CXX_STANDARD 17)
install(TARGETS IOStorageFamily DESTINATION System/Library/Extensions)
