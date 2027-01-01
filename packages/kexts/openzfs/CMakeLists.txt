set(source ${UPSTREAM}/openzfs)
file(STRINGS ${source}/META meta REGEX "^(Version|Release):")
string(REGEX REPLACE ".*Version: *([^;]*);Release: *(.*)" "\\1;\\2" meta "${meta}")
list(GET meta 0 version)
list(GET meta 1 release)

# What configure would write, as far as the extension uses it
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/zfs_config.h.new "#define SYSTEM_MACOS 1
#define ZFS_META_NAME \"zfs\"
#define ZFS_META_VERSION \"${version}\"
#define ZFS_META_RELEASE \"${release}\"
#define ZFS_META_ALIAS \"zfs-${version}-${release}\"
")
file(COPY_FILE ${CMAKE_CURRENT_BINARY_DIR}/zfs_config.h.new ${CMAKE_CURRENT_BINARY_DIR}/zfs_config.h ONLY_IF_DIFFERENT)
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/zfs_gitrev.h "#define ZFS_META_GITREV \"zfs-${version}-${release}\"\n")

# The sources are those in OpenZFS's makefile, except for the ones for ARM.
file(STRINGS ${source}/module/os/macos/Makefile.am sources REGEX "^[ \t]*%D%/.*\\.(c|cpp|S)( \\\\)?$")
list(FILTER sources EXCLUDE REGEX "asm-aarch64")
list(TRANSFORM sources REPLACE "^[ \t]*%D%/([^ ]*).*" "${source}/module/os/macos/\\1")

# Upstream sets the version with PlistBuddy.
file(READ ${source}/module/os/macos/zfs/Info.plist plist)
string(REGEX REPLACE "(<key>CFBundle(ShortVersionString|Version)</key>[ \t\n]*<string>)[^<]*" "\\1${version}" plist "${plist}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Info.plist "${plist}")

add_kext_bundle(zfs KERNEL_PRIVATE INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    BUNDLE_IDENTIFIER org.openzfsonosx.zfs BUNDLE_VERSION ${version})
# zfs_osx.cpp has its own.
set_property(TARGET zfs PROPERTY SOURCES "")
enable_language(ASM)
target_sources(zfs PRIVATE ${sources})
target_include_directories(zfs BEFORE PRIVATE
    ${source}/include/os/macos/spl
    ${source}/include/os/macos/zfs
    ${source}/module/icp/include
    ${source}/include
    ${CMAKE_CURRENT_BINARY_DIR}
    ${FRAMEWORKS}/Kernel.framework/Headers)
target_compile_definitions(zfs PRIVATE __KERNEL__ _KERNEL KERNEL KERNEL_PRIVATE DRIVER_PRIVATE NDEBUG
    NAMEDSTREAMS=1 __DARWIN_64_BIT_INO_T=1 APPLE NeXT)
execute_process(COMMAND ${CMAKE_C_COMPILER} -print-resource-dir
    OUTPUT_VARIABLE resources OUTPUT_STRIP_TRAILING_WHITESPACE COMMAND_ERROR_IS_FATAL ANY)
target_compile_options(zfs PRIVATE -fno-builtin-printf
    "SHELL:-idirafter ${resources}/include"
    "SHELL:-idirafter ${source}/module/zstd/include"
    "SHELL:-include ${CMAKE_CURRENT_BINARY_DIR}/zfs_config.h"
    "SHELL:-include ${source}/include/sys/simd_config.h"
    "SHELL:-include ${source}/module/zstd/include/zstd_compat_wrapper.h")
# OpenZFS keeps its debug messages in memory, and also copies them to the console. kprintf sends the copies to the serial
# port instead, if the boot argument debug asks for that.
set_source_files_properties(${source}/module/os/macos/zfs/zfs_debug.c PROPERTIES COMPILE_DEFINITIONS printf=kprintf)
target_link_libraries(zfs PRIVATE IOStorageFamilyHeaders)
install(TARGETS zfs DESTINATION System/Library/Extensions)
