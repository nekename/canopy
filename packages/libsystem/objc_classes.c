/* libsystem_trace and libxpc mark their objects with Objective-C classes. As libdispatch is built without
 * Objective-C, it takes these for its own classes, which hold two optional functions for disposal. */
#define CLASS(name) void *name[5] __asm__("_OBJC_CLASS_$_" #name) __attribute__((visibility("default")))
CLASS(OS_object);
CLASS(OS_xpc_object);
CLASS(OS_xpc_connection);
CLASS(OS_xpc_pipe);
