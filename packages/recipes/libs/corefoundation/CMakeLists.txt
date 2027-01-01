# CoreFoundation and Foundation. Upstream's own build of the first needs a Swift compiler, as it is part of Foundation there.
cmake_minimum_required(VERSION 3.24)
project(CoreFoundation C OBJC ASM)

add_compile_options(-w $<$<COMPILE_LANGUAGE:C,OBJC>:-fblocks> $<$<COMPILE_LANGUAGE:C,OBJC>:-fexceptions> -fno-common
    -Wno-int-conversion -Wno-incompatible-function-pointer-types)
add_compile_definitions(DEPLOYMENT_RUNTIME_OBJC=1 INCLUDE_OBJC=1)
link_libraries(objc icucore)

# The recipe passes the directories of the sources as CF and PUREDARWIN.
set(P ${PUREDARWIN}/src/Frameworks/CoreFoundation)
file(GLOB SOURCES ${CF}/*.c ${P}/Bridging.subproj/*.[cm] ${P}/Parsing.subproj/CFXML*.c ${P}/*/*_PureDarwin.c)
list(FILTER SOURCES EXCLUDE REGEX NSBlock) # classes.m instead
list(APPEND SOURCES classes.m ${P}/RunLoop.subproj/CFFileDescriptor.c ${P}/String.subproj/CFStringTokenizer.c)
set_source_files_properties(${SOURCES} PROPERTIES LANGUAGE OBJC)
add_library(CoreFoundation SHARED ${SOURCES})
target_include_directories(CoreFoundation PRIVATE ${CF}/include ${CF}/internalInclude
    ${P}/Base.subproj ${P}/Bridging.subproj ${CMAKE_CURRENT_BINARY_DIR}/include)
target_compile_definitions(CoreFoundation PRIVATE CF_BUILDING_CF U_SHOW_DRAFT_API HAVE_STRUCT_TIMESPEC
    PD_CF_STRING_CLASS_FROM_FOUNDATION=1)
target_compile_options(CoreFoundation PRIVATE -include CoreFoundation_Prefix.h -fconstant-cfstrings -fdollars-in-identifiers)

# The linker records the stand-in as Foundation, which replaces it when a program starts.
add_library(names SHARED names.s)
set_target_properties(names PROPERTIES LINKER_LANGUAGE C)
target_link_options(names PRIVATE -Wl,-install_name,/System/Library/Frameworks/Foundation.framework/Versions/C/Foundation)
add_dependencies(CoreFoundation names)
target_link_options(CoreFoundation PRIVATE -Wl,-init,___CFInitialize -Wl,-dead_strip -Wl,-alias_list,${CF}/SymbolAliases
    -Wl,-upward_library,$<TARGET_FILE:names> -Wl,-reexported_symbols_list,${CMAKE_CURRENT_BINARY_DIR}/reexports)
set_target_properties(CoreFoundation PROPERTIES FRAMEWORK TRUE FRAMEWORK_VERSION A
    MACHO_COMPATIBILITY_VERSION 150 MACHO_CURRENT_VERSION 6.4.4
    MACOSX_FRAMEWORK_INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    INSTALL_NAME_DIR /System/Library/Frameworks BUILD_WITH_INSTALL_NAME_DIR TRUE)

set(F ${PUREDARWIN}/src/Frameworks/Foundation)
file(GLOB SOURCES ${F}/*/*.m)
list(FILTER SOURCES EXCLUDE REGEX "NSNull|NSConstantString") # CoreFoundation has these
add_library(Foundation SHARED ${SOURCES})
target_include_directories(Foundation PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/include)
target_compile_definitions(Foundation PRIVATE __PUREDARWIN__=1)
target_link_libraries(Foundation PRIVATE CoreFoundation ffi xml2)
set_target_properties(Foundation PROPERTIES FRAMEWORK TRUE FRAMEWORK_VERSION C
    MACHO_COMPATIBILITY_VERSION 300 MACHO_CURRENT_VERSION 4040
    MACOSX_FRAMEWORK_INFO_PLIST ${F}/Info.plist
    INSTALL_NAME_DIR /System/Library/Frameworks BUILD_WITH_INSTALL_NAME_DIR TRUE)
