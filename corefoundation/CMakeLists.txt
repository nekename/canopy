# CoreFoundation. Upstream's own build needs a Swift compiler, as it is part of Foundation there.
cmake_minimum_required(VERSION 3.24)
project(CoreFoundation C)

set(CF /build/src/swift-corelibs-foundation/Sources/CoreFoundation)
file(GLOB SOURCES ${CF}/*.c)
add_library(CoreFoundation SHARED ${SOURCES}
    /canopy/upstream/PureDarwin/src/Frameworks/CoreFoundation/AppServices.subproj/CFNotificationCenter_PureDarwin.c)
target_include_directories(CoreFoundation PRIVATE ${CF}/include ${CF}/internalInclude ${CMAKE_CURRENT_BINARY_DIR}/include)
target_compile_definitions(CoreFoundation PRIVATE CF_BUILDING_CF U_SHOW_DRAFT_API HAVE_STRUCT_TIMESPEC)
target_compile_options(CoreFoundation PRIVATE -include CoreFoundation_Prefix.h -fblocks -fexceptions -fconstant-cfstrings
    -fdollars-in-identifiers -fno-common -w -Wno-int-conversion -Wno-incompatible-function-pointer-types)
target_link_options(CoreFoundation PRIVATE -Wl,-init,___CFInitialize -Wl,-dead_strip
    -Wl,-alias_list,${CF}/SymbolAliases)
target_link_libraries(CoreFoundation PRIVATE icucore)
set_target_properties(CoreFoundation PROPERTIES FRAMEWORK TRUE FRAMEWORK_VERSION A
    MACHO_COMPATIBILITY_VERSION 150 MACHO_CURRENT_VERSION 6.4.4
    MACOSX_FRAMEWORK_INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    INSTALL_NAME_DIR /System/Library/Frameworks BUILD_WITH_INSTALL_NAME_DIR TRUE)
