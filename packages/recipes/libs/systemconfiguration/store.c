// The store in which configd keeps the state of the network on macOS. Canopy has no configd, so it is empty.
#include <SystemConfiguration/SystemConfiguration.h>
#include <unistd.h>

const CFStringRef kSCDynamicStoreUseSessionKeys = CFSTR("UseSessionKeys");

static _Thread_local int error;

int SCError(void) {
    return error;
}

const char *SCErrorString(int status) {
    return status == kSCStatusOK ? "Success!" : status == kSCStatusNoKey ? "No such key" : "Configuration daemon not available";
}

CFErrorRef SCCopyLastError(void) {
    return CFErrorCreate(NULL, CFSTR("com.apple.SystemConfiguration"), error, NULL);
}

static const void *fail(int status) {
    error = status;
    return NULL;
}

// Programs only pass the store around, so any object will do.
CFTypeID SCDynamicStoreGetTypeID(void) {
    return CFDictionaryGetTypeID();
}

SCDynamicStoreRef SCDynamicStoreCreateWithOptions(CFAllocatorRef allocator, CFStringRef name, CFDictionaryRef options,
    SCDynamicStoreCallBack callout, SCDynamicStoreContext *context) {
    return (SCDynamicStoreRef)CFDictionaryCreateMutable(allocator, 0, NULL, NULL);
}

SCDynamicStoreRef SCDynamicStoreCreate(CFAllocatorRef allocator, CFStringRef name, SCDynamicStoreCallBack callout,
    SCDynamicStoreContext *context) {
    return SCDynamicStoreCreateWithOptions(allocator, name, NULL, callout, context);
}

static CFDictionaryRef empty(void) {
    return CFDictionaryCreate(NULL, NULL, NULL, 0, &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
}

CFDictionaryRef SCDynamicStoreCopyProxies(SCDynamicStoreRef store) {
    return empty();
}

CFDictionaryRef SCDynamicStoreCopyMultiple(SCDynamicStoreRef store, CFArrayRef keys, CFArrayRef patterns) {
    return empty();
}

CFArrayRef SCDynamicStoreCopyKeyList(SCDynamicStoreRef store, CFStringRef pattern) {
    return CFArrayCreate(NULL, NULL, 0, &kCFTypeArrayCallBacks);
}

CFPropertyListRef SCDynamicStoreCopyValue(SCDynamicStoreRef store, CFStringRef key) {
    return fail(kSCStatusNoKey);
}

CFStringRef SCDynamicStoreCopyLocation(SCDynamicStoreRef store) {
    return fail(kSCStatusNoKey);
}

CFStringRef SCDynamicStoreCopyConsoleUser(SCDynamicStoreRef store, uid_t *uid, gid_t *gid) {
    return fail(kSCStatusNoKey);
}

CFStringRef SCDynamicStoreCopyLocalHostName(SCDynamicStoreRef store) {
    char name[256] = "";
    gethostname(name, sizeof name - 1);
    name[strcspn(name, ".")] = 0;
    return CFStringCreateWithCString(NULL, name, kCFStringEncodingUTF8);
}

CFStringRef SCDynamicStoreCopyComputerName(SCDynamicStoreRef store, CFStringEncoding *encoding) {
    if (encoding) *encoding = kCFStringEncodingUTF8;
    return SCDynamicStoreCopyLocalHostName(store);
}

// Nothing ever changes, so programs that wait for that are never called.
Boolean SCDynamicStoreSetNotificationKeys(SCDynamicStoreRef store, CFArrayRef keys, CFArrayRef patterns) {
    return TRUE;
}

CFArrayRef SCDynamicStoreCopyNotifiedKeys(SCDynamicStoreRef store) {
    return SCDynamicStoreCopyKeyList(store, NULL);
}

Boolean SCDynamicStoreSetDispatchQueue(SCDynamicStoreRef store, dispatch_queue_t queue) {
    return TRUE;
}

CFRunLoopSourceRef SCDynamicStoreCreateRunLoopSource(CFAllocatorRef allocator, SCDynamicStoreRef store, CFIndex order) {
    return CFRunLoopSourceCreate(allocator, order, &(CFRunLoopSourceContext){});
}

#define CHANGE(name, ...) Boolean name(SCDynamicStoreRef store, __VA_ARGS__) { return fail(kSCStatusNoStoreServer) != NULL; }
CHANGE(SCDynamicStoreAddValue, CFStringRef key, CFPropertyListRef value)
CHANGE(SCDynamicStoreAddTemporaryValue, CFStringRef key, CFPropertyListRef value)
CHANGE(SCDynamicStoreSetValue, CFStringRef key, CFPropertyListRef value)
CHANGE(SCDynamicStoreSetMultiple, CFDictionaryRef set, CFArrayRef remove, CFArrayRef notify)
CHANGE(SCDynamicStoreRemoveValue, CFStringRef key)
CHANGE(SCDynamicStoreNotifyValue, CFStringRef key)
