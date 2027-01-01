/* What libdispatch uses of Foundation, which is built long after it. It looks the class up when it runs. */
#include <objc/NSObject.h>

#define NS_RETURNS_INNER_POINTER __attribute__((objc_returns_inner_pointer))
#define NSMakeRange(location, length) ((NSRange){location, length})

typedef struct _NSZone NSZone;
typedef NSUInteger NSStringEncoding;
typedef NSUInteger NSStringEncodingConversionOptions;
typedef struct { NSUInteger location, length; } NSRange;
enum { NSUTF8StringEncoding = 4 };

@interface NSString : NSObject
@property (readonly) NSUInteger length;
+ (instancetype)stringWithUTF8String:(const char *)string;
+ (instancetype)stringWithFormat:(NSString *)format, ...;
- (BOOL)getBytes:(void *)buffer maxLength:(NSUInteger)size usedLength:(NSUInteger *)used encoding:(NSStringEncoding)encoding
		options:(NSStringEncodingConversionOptions)options range:(NSRange)range remainingRange:(NSRange *)left;
@end
