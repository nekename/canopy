cmake_minimum_required(VERSION 3.25)
project(canopy-libsystem C CXX OBJC OBJCXX ASM)

# The parts of libSystem that have no Xcode project that can be used: Apple does not publish them, or their projects
# need more than xcbuild supports. build.sh links the results.
set(UPSTREAM /canopy/upstream)
set(SOURCES /build/src)
set(LLVM /build/obj/libsystem/llvm/install)
set(PUREDARWIN ${UPSTREAM}/PureDarwin/src/Libraries)
set(SDK ${CMAKE_OSX_SYSROOT})
set(CMAKE_C_STANDARD 23)
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_OBJC_STANDARD 17)

add_compile_options(-w -Os -fno-stack-protector
    $<$<COMPILE_LANGUAGE:C,CXX,OBJC,OBJCXX>:-fdollars-in-identifiers> $<$<COMPILE_LANGUAGE:C>:-Wno-int-conversion>
    $<$<COMPILE_LANGUAGE:C>:-Wno-incompatible-function-pointer-types>)
add_compile_definitions(PRIVATE=1 __DARWIN_ONLY_UNIX_CONFORMANCE=1 _FORTIFY_SOURCE=0)
set(PRIVATE_HEADERS ${SDK}/System/Library/Frameworks/System.framework/PrivateHeaders)
include_directories(SYSTEM ${PRIVATE_HEADERS} ${SDK}/usr/local/include)

# Assembles Apple's .s files, which need preprocessing.
function(assembly)
    set_source_files_properties(${ARGN} PROPERTIES LANGUAGE ASM COMPILE_OPTIONS "-xassembler-with-cpp")
endfunction()

set(mig ${CMAKE_CURRENT_BINARY_DIR}/mig)
file(MAKE_DIRECTORY ${mig})
# mig(<defs> [flags...]) generates both sides of a Mach interface in ${mig}
function(mig defs)
    get_filename_component(name ${defs} NAME_WE)
    add_custom_command(OUTPUT ${mig}/${name}User.c ${mig}/${name}Server.c ${mig}/${name}.h ${mig}/${name}Server.h
        COMMAND ${CMAKE_COMMAND} -E env MIGCC=${CMAKE_C_COMPILER} MIGCOM=/opt/toolchain/bin/migcom /opt/toolchain/bin/mig
            -arch x86_64 -isysroot ${SDK} -novouchers -I${PRIVATE_HEADERS} ${ARGN} -header ${mig}/${name}.h
            -user ${mig}/${name}User.c -sheader ${mig}/${name}Server.h -server ${mig}/${name}Server.c ${defs}
        DEPENDS ${defs})
endfunction()

# libplatform
set(P ${SOURCES}/libplatform)
file(GLOB PLATFORM_ASSEMBLY ${P}/src/*/x86_64/*.s)
file(GLOB_RECURSE PLATFORM_SOURCES ${P}/src/*.c)
list(FILTER PLATFORM_SOURCES EXCLUDE REGEX "/(i386|arm|arm64|arm64e|exclavekit)/|force_libplatform")
assembly(${PLATFORM_ASSEMBLY})
add_library(system_platform_objects OBJECT ${PLATFORM_SOURCES} ${PLATFORM_ASSEMBLY})
add_library(platform_static STATIC ${PLATFORM_SOURCES} ${PLATFORM_ASSEMBLY})
target_compile_definitions(platform_static PRIVATE VARIANT_DYLD=1 VARIANT_NO_RESOLVERS=1 VARIANT_STATIC=1)
foreach(target system_platform_objects platform_static)
    target_include_directories(${target} BEFORE PRIVATE ${P}/private ${P}/include ${P}/internal ${P}/src/os/resolver)
    target_compile_options(${target} PRIVATE -fno-common -momit-leaf-frame-pointer)
    target_compile_definitions(${target} PRIVATE CONFIG_MTE=0 OSATOMIC_USE_INLINED=0 OSATOMIC_DEPRECATED=0
        OSSPINLOCK_USE_INLINED=0 OSSPINLOCK_DEPRECATED=0 OS_UNFAIR_LOCK_INLINE=0)
endforeach()

add_library(CrashReporterClient STATIC ${PUREDARWIN}/CrashReporterClient/CrashReporterClient.c)

# dyld
set(D ${SOURCES}/dyld)
file(GLOB MACH_O_SOURCES ${D}/mach_o/*.cpp)
set(DYLD_SOURCES
    common/AAREncoder.cpp common/CachePatching.cpp common/CRC32c.cpp common/Diagnostics.cpp
    common/DyldSharedCache.cpp common/FileManager.cpp common/MachOAnalyzer.cpp
    common/MachOFile.cpp common/MachOLayout.cpp common/MachOLoaded.cpp
    common/MetadataVisitor.cpp common/MurmurHash.cpp common/ObjCVisitor.cpp
    common/OptimizerSwift.cpp common/PerfectHash.cpp common/ProcessAtlas.cpp
    common/PropertyList.cpp common/SwiftVisitor.cpp common/TargetPolicy.cpp
    common/Utilities.cpp
    dyld/DyldAPIs.cpp dyld/DyldDelegates.cpp dyld/dyldMain.cpp dyld/DyldProcessConfig.cpp
    dyld/DyldRuntimeState.cpp dyld/ExternallyViewableState.cpp dyld/glue.c
    dyld/JustInTimeLoader.cpp dyld/Loader.cpp dyld/PrebuiltLoader.cpp dyld/PrebuiltObjC.cpp
    dyld/PrebuiltSwift.cpp dyld/PremappedLoader.cpp dyld/RemoteNotificationResponder.cpp
    dyld/SharedCacheRuntime.cpp dyld/Tracing.cpp
    libdyld_introspection/dyld_introspection.cpp
    lsl/Allocator.cpp lsl/PVLEInt64.cpp
    dyld/dyldStartup.s lsl/ProtectedStack.s)
list(TRANSFORM DYLD_SOURCES PREPEND ${D}/)
set(LIBDYLD_SOURCES common/CRC32c.cpp
    common/Diagnostics.cpp common/DyldSharedCache.cpp common/FileManager.cpp
    common/MachOFile.cpp common/MachOLayout.cpp common/MachOLoaded.cpp
    common/ProcessAtlas.cpp common/SafeVMPrimitives.cpp common/TargetPolicy.cpp
    common/Utilities.cpp
    libdyld/dyld_process_info.cpp libdyld/dyld_process_info_notify.cpp
    libdyld/libdyldGlue.cpp libdyld/LibSystemHelpers.cpp libdyld/ThreadLocalVariables.cpp
    libdyld/utils.cpp libdyld/threadLocalHelpers.s
    libdyld_introspection/dyld_introspection.cpp
    lsl/Allocator.cpp lsl/PVLEInt64.cpp)
list(TRANSFORM LIBDYLD_SOURCES PREPEND ${D}/)
assembly(${D}/dyld/dyldStartup.s ${D}/lsl/ProtectedStack.s ${D}/libdyld/threadLocalHelpers.s)

add_library(dylinker_objects OBJECT ${DYLD_SOURCES} ${MACH_O_SOURCES}
    ${PUREDARWIN}/dyld4/pd_dyld4_dyld_glue.c ${PUREDARWIN}/dyld4/pd_dyld4_malloc.cpp)
target_compile_definitions(dylinker_objects PRIVATE BUILDING_DYLD=1)
add_library(dyld_objects OBJECT ${LIBDYLD_SOURCES} ${MACH_O_SOURCES} ${PUREDARWIN}/dyld4/pd_libdyld4_extras.c)
target_compile_definitions(dyld_objects PRIVATE BUILDING_LIBDYLD=1)
foreach(target dylinker_objects dyld_objects)
    target_include_directories(${target} SYSTEM BEFORE PRIVATE ${LLVM}/include/c++/v1
        ${SOURCES}/llvm/libunwind/include ${SOURCES}/llvm/compiler-rt/include)
    target_include_directories(${target} PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/dyld
        ${D}/dyld ${D}/common ${D}/mach_o ${D}/lsl ${D}/libdyld ${D}/libdyld_introspection
        ${D}/include ${D}/include/mach-o ${D}/cache_builder ${D}/other-tools)
    target_compile_definitions(${target} PRIVATE DYLD_VERSION=1378 _LIBCPP_NO_EXCEPTIONS=1
        CORECRYPTO_DONOT_USE_TRANSPARENT_UNION)
    target_compile_options(${target} PRIVATE $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti;-fno-exceptions;-nostdinc++>)
endforeach()

# libm
set(OPENLIBM_SUPPRESS_WARNINGS ON)
set(BUILD_SHARED_LIBS OFF)
add_subdirectory(${UPSTREAM}/openlibm openlibm)
# Its functions for the floating-point environment use another layout than macOS, so it keeps them to itself.
foreach(name clearexcept getexceptflag setexceptflag raiseexcept testexcept getround setround getenv holdexcept setenv updateenv)
    target_compile_definitions(openlibm PRIVATE fe${name}=openlibm_fe${name})
endforeach()
file(GLOB LIBM_EXTRAS ${PUREDARWIN}/libSystem/libc/libm/pd_libm_*.c)
add_library(system_m_objects OBJECT ${LIBM_EXTRAS} math.c)

# libxpc
set(X ${PUREDARWIN}/XPC)
foreach(defs launchd/job launchd/job_forward launchd/job_reply launchd/internal launchd/domain)
    mig(${X}/${defs}.defs -I${X}/launchd -I${SOURCES}/libxpc/include)
endforeach()
mig(${SOURCES}/libxpc/helper.defs -I${X}/launchd -I${SOURCES}/libxpc/include)
set(MIG_SOURCES ${mig}/helperServer.c)
foreach(name helper job job_forward job_reply internal domain)
    list(APPEND MIG_SOURCES ${mig}/${name}User.c)
endforeach()
file(GLOB XPC_SOURCES ${SOURCES}/libxpc/*.[cm] ${X}/libnv/*.c)
set_source_files_properties(${MIG_SOURCES} PROPERTIES COMPILE_OPTIONS "-include;core.h")
add_library(xpc_objects OBJECT ${XPC_SOURCES} ${MIG_SOURCES})
target_include_directories(xpc_objects PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/mig ${SOURCES}/libxpc ${SOURCES}/libxpc/include
    ${X}/launchd ${X}/libnv ${PUREDARWIN}/libdarwin/pd-compat-include ${SOURCES}/Libc/fbsdcompat ${SOURCES}/Libc/darwin ${SOURCES}/Libc)

# libsystem_trace
file(GLOB TRACE_SOURCES ${SOURCES}/libsystem_trace/*.c)
add_library(system_trace_objects OBJECT ${TRACE_SOURCES} trace.c hooks.c)
target_include_directories(system_trace_objects PRIVATE ${SOURCES}/libsystem_trace)

# libsystem_coreservices
add_library(system_coreservices_objects OBJECT coreservices.c)

# libsystem_sandbox
add_library(system_sandbox_objects OBJECT ${PUREDARWIN}/libsandbox/sandbox.c ${PUREDARWIN}/libsandbox/sbpl.c
    ${X}/launchd/pd_sandbox_check.c)
set_source_files_properties(${X}/launchd/pd_sandbox_check.c PROPERTIES COMPILE_OPTIONS "-iquote;${X}/launchd/System-compat")
target_include_directories(system_sandbox_objects PRIVATE ${PUREDARWIN}/libsandbox ${PUREDARWIN}/libsandbox/include ${SOURCES}/Libc/darwin)

# corecrypto
include(${UPSTREAM}/corecrypto/pd/corecrypto-pd.cmake)
pd_corecrypto_sources(CORECRYPTO_SOURCES ${PD_CORECRYPTO_COMPONENTS})
add_library(corecrypto_objects OBJECT ${CORECRYPTO_SOURCES})
target_include_directories(corecrypto_objects BEFORE PRIVATE ${PD_CORECRYPTO_INCLUDE_DIRS})
# for dyld
add_library(corecrypto_static STATIC $<TARGET_OBJECTS:corecrypto_objects>)

# libsystem_dnssd
set(M ${SOURCES}/mDNSResponder/mDNSShared)
add_library(system_dnssd_objects OBJECT ${M}/dnssd_clientstub.c ${M}/dnssd_clientlib.c ${M}/dnssd_ipc.c)
target_compile_definitions(system_dnssd_objects PRIVATE MDNS_NO_STRICT=1)
target_include_directories(system_dnssd_objects PRIVATE ${M} ${SOURCES}/mDNSResponder/mDNSCore)

# libmacho
set(C ${UPSTREAM}/cctools-port/cctools)
add_library(macho_objects OBJECT ${C}/libmacho/arch.c ${C}/libmacho/get_end.c ${C}/libmacho/getsecbyname.c
    ${C}/libmacho/getsegbyname.c ${C}/libmacho/swap.c)
target_include_directories(macho_objects BEFORE PRIVATE ${C}/include)
target_compile_definitions(macho_objects PRIVATE __private_extern__=extern)

# CommonCrypto
set(CC ${SOURCES}/CommonCrypto)
file(GLOB COMMON_CRYPTO_SOURCES ${CC}/lib/*.c ${CC}/libcn/*.c)
# corecrypto has no public key cryptography yet
list(FILTER COMMON_CRYPTO_SOURCES EXCLUDE REGEX "Common(BigNum|DH|ECCryptor|RSACryptor|CollabKeyGen)\\.c|dummy\\.c")
add_library(commonCrypto_objects OBJECT ${COMMON_CRYPTO_SOURCES})
target_include_directories(commonCrypto_objects PRIVATE ${CC}/include ${CC}/include/Private ${CC}/include/Private/CommonCrypto
    ${CC}/libcn ${CC}/lib ${PD_CORECRYPTO_INCLUDE_DIRS})

# libsystem_configuration
set(S ${SOURCES}/configd)
add_library(system_configuration_objects OBJECT ${S}/dnsinfo/dnsinfo_copy.c ${S}/nwi/network_information.c
    ${S}/nwi/network_state_information_priv.c ${S}/libSystemConfiguration/libSystemConfiguration_client.c)
target_include_directories(system_configuration_objects BEFORE PRIVATE ${PUREDARWIN}/libSystemConfiguration/pd-compat-include
    ${PUREDARWIN}/libSystemConfiguration/nwi ${S}/libSystemConfiguration ${S}/dnsinfo ${S}/nwi ${S}/config-agent-info ${CC}/include)

# libobjc
set(O ${SOURCES}/objc4/runtime)
file(GLOB OBJC_ASSEMBLY ${O}/*-x86_64.s ${O}/objc-sel-table.s ${O}/Messengers.subproj/objc-msg-x86_64.s)
file(GLOB OBJC_SOURCES ${O}/*.m ${O}/*.mm)
assembly(${OBJC_ASSEMBLY})
# Every DTrace probe as a macro that does nothing
file(STRINGS ${O}/objc-probes.d PROBES REGEX "^ *probe ")
set(PROBES_HEADER "")
foreach(probe ${PROBES})
    string(REGEX REPLACE "^ *probe ([a-z_]+).*" "\\1" probe "${probe}")
    string(REPLACE "__" "_" probe "${probe}")
    string(TOUPPER "${probe}" probe)
    string(APPEND PROBES_HEADER "#define OBJC_RUNTIME_${probe}(...)\n#define OBJC_RUNTIME_${probe}_ENABLED() 0\n")
endforeach()
file(CONFIGURE OUTPUT objc/objc-probes.h CONTENT "${PROBES_HEADER}")
add_library(objc_objects OBJECT ${OBJC_SOURCES} ${OBJC_ASSEMBLY})
target_include_directories(objc_objects BEFORE PRIVATE ${O} ${CMAKE_CURRENT_BINARY_DIR}/objc ${SOURCES}/llvm/libunwind/include)
target_compile_definitions(objc_objects PRIVATE NDEBUG=1 OS_OBJECT_USE_OBJC=0)
target_compile_options(objc_objects PRIVATE -fvisibility=hidden -fvisibility-inlines-hidden -fno-common
    $<$<COMPILE_LANGUAGE:OBJCXX>:-fobjc-weak;-fno-rtti;-std=gnu++20>)

# libdispatch
set(D ${SOURCES}/libdispatch)
mig(${D}/src/protocol.defs)
mig(${D}/src/firehose/firehose.defs -I${D}/src/firehose)
mig(${D}/src/firehose/firehose_reply.defs -I${D}/src/firehose)
file(GLOB DISPATCH_SOURCES ${D}/src/*.c ${D}/src/block.cpp ${D}/src/event/*.c ${D}/src/*.m ${D}/src/*.mm)
list(APPEND DISPATCH_SOURCES ${D}/src/shims/lock.c ${D}/src/shims/yield.c ${D}/src/firehose/firehose_buffer.c)
list(FILTER DISPATCH_SOURCES EXCLUDE REGEX "event_(epoll|windows)|introspection\\.c")
add_library(dispatch_objects OBJECT ${DISPATCH_SOURCES} ${mig}/protocolUser.c ${mig}/protocolServer.c
    ${mig}/firehoseUser.c ${mig}/firehose_replyServer.c)
target_include_directories(dispatch_objects BEFORE PRIVATE dispatch ${D} ${D}/private ${D}/src ${mig})
target_compile_definitions(dispatch_objects PRIVATE __DARWIN_NON_CANCELABLE=1 USE_OBJC=1 HAVE_OBJC=1 DISPATCH_USE_DTRACE=0
    OS_ATOMIC_CONFIG_MEMORY_ORDER_DEPENDENCY=1 DISPATCH_SEND_ACTIVITY_IN_MSGV=1 __PTHREAD_EXPOSE_INTERNALS__=1)
target_compile_options(dispatch_objects PRIVATE -fblocks -fvisibility=hidden -fno-common -momit-leaf-frame-pointer
    $<$<COMPILE_LANGUAGE:CXX>:-fno-exceptions> $<$<COMPILE_LANGUAGE:CXX>:-fno-rtti>)
set_target_properties(dispatch_objects PROPERTIES CXX_STANDARD 11)
