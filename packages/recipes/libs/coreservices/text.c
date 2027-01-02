// Functions for text that PureDarwin's CoreServices lacks
#include <CoreServices/CoreServices.h>

typedef struct TECObject *TECObjectRef;

// Converters keep nothing between calls.
OSStatus TECClearConverterContextInfo(TECObjectRef converter) {
    return converter ? noErr : paramErr;
}

OSStatus UCCompareTextDefault(UCCollateOptions options, const UniChar *text1, UniCharCount length1, const UniChar *text2,
                              UniCharCount length2, Boolean *equivalent, SInt32 *order) {
    CollatorRef collator;
    OSStatus status = UCCreateCollator(NULL, 0, options, &collator);
    if (status != noErr) return status;
    status = UCCompareText(collator, text1, length1, text2, length2, equivalent, order);
    UCDisposeCollator(&collator);
    return status;
}
