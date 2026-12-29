set(source ${UPSTREAM}/libpthread)
set(puredarwin ${PUREDARWIN_SOURCE_DIR}/src/Kernel)

file(READ ${source}/kern/pthread-Info.plist plist)
string(REPLACE "\${EXECUTABLE_NAME}" pthread plist "${plist}")
string(REPLACE "\${PRODUCT_NAME}" pthread plist "${plist}")
string(REPLACE "$(PRODUCT_BUNDLE_IDENTIFIER)" com.apple.kec.pthread plist "${plist}")
file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/Info.plist "${plist}")

add_kext_bundle(pthread KERNEL_PRIVATE INFO_PLIST ${CMAKE_CURRENT_BINARY_DIR}/Info.plist
    BUNDLE_IDENTIFIER com.apple.kec.pthread BUNDLE_VERSION 1
    MAIN_FUNCTION pthread_start ANTIMAIN_FUNCTION pthread_stop)
target_sources(pthread PRIVATE
    ${source}/kern/kern_init.c ${source}/kern/kern_support.c ${source}/kern/kern_synch.c)

# Apple builds it against internal headers. PureDarwin has what the public ones lack. The scheduler options
# are the ones the kernel is configured with, as they decide the layout of its threads.
target_include_directories(pthread BEFORE PRIVATE ${puredarwin}/Extensions/Core/pthread/compat)
target_include_directories(pthread PRIVATE ${source} ${source}/private ${source}/include)
target_compile_options(pthread PRIVATE
    "SHELL:-idirafter /build/dst/usr/local/include" "SHELL:-idirafter ${FRAMEWORKS}/System.framework/PrivateHeaders")
target_compile_definitions(pthread PRIVATE XNU_KERNEL_PRIVATE MACH_KERNEL_PRIVATE PRIVATE=1
    ABSOLUTETIME_SCALAR_TYPE NEEDS_SCHED_CALL_T __PTHREAD_EXPOSE_INTERNALS__
    CONFIG_SCHED_TIMESHARE_CORE=1 CONFIG_SCHED_CLUTCH=0 CONFIG_SCHED_EDGE=0 CONFIG_SCHED_SMT=1)
target_compile_options(pthread PRIVATE
    "SHELL:-include ${UPSTREAM}/xnu/EXTERNAL_HEADERS/stdatomic.h"
    "SHELL:-include ${puredarwin}/xnu/EXTERNAL_HEADERS/pd_pthread_sched.h"
    -Wno-int-conversion -Wno-implicit-function-declaration -Wno-incompatible-library-redeclaration)
install(TARGETS pthread DESTINATION System/Library/Extensions)
