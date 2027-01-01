// The parts of CoreFoundation's classes that PureDarwin does differently.
#include <Block.h>
#include <CoreFoundation/CoreFoundation.h>
#include <objc/NSObject.h>
#include <objc/runtime.h>

extern void _CFRuntimeBridgeClasses(CFTypeID type, const char *name);

// Blocks defines its classes itself, and expects CoreFoundation to give them a parent that copies them.
@interface NSBlock : NSObject
@end

@implementation NSBlock
- (id)copy {
    return (id)Block_copy((void *)self);
}

- (id)copyWithZone:(struct _NSZone *)zone {
    return (id)Block_copy((void *)self);
}
@end

__attribute__((constructor)) static void setup(void) {
#pragma clang diagnostic ignored "-Wdeprecated-declarations"
    for (const char *const *name = (const char *const[]){"__NSStackBlock__", "__NSMallocBlock__", "__NSGlobalBlock__", NULL}; *name; name++)
        class_setSuperclass(objc_getClass(*name), [NSBlock class]);
    // Foundation creates the array behind @[] before it sets the class of arrays.
    _CFRuntimeBridgeClasses(CFArrayGetTypeID(), "__NSCFArray");
}
