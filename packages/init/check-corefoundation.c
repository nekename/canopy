/* Checks that programs can use CoreFoundation, ICU, libiconv and the time zones. */
#include <CoreFoundation/CoreFoundation.h>
#include <iconv.h>
#include <mach/mach.h>
#include <stdio.h>
#include <string.h>

static void
receive(CFMachPortRef port, void *message, CFIndex size, void *info)
{
	*(bool *)info = ((mach_msg_header_t *)message)->msgh_id == 42;
	CFRunLoopStop(CFRunLoopGetCurrent());
}

int
main(void)
{
	/* A property list, there and back */
	const void *keys[] = { CFSTR("name") }, *values[] = { CFSTR("Canopy") };
	CFDictionaryRef dictionary = CFDictionaryCreate(NULL, keys, values, 1, &kCFTypeDictionaryKeyCallBacks,
			&kCFTypeDictionaryValueCallBacks);
	CFDataRef data = CFPropertyListCreateData(NULL, dictionary, kCFPropertyListXMLFormat_v1_0, 0, NULL);
	CFPropertyListRef copy = data ? CFPropertyListCreateWithData(NULL, data, 0, NULL, NULL) : NULL;
	bool lists = copy != NULL && CFEqual(dictionary, copy);

	/* A date, which needs ICU's data and a time zone */
	char date[64] = "";
	CFTimeZoneRef zone = CFTimeZoneCreateWithName(NULL, CFSTR("Europe/Berlin"), false);
	CFLocaleRef locale = CFLocaleCreate(NULL, CFSTR("de_DE"));
	CFDateFormatterRef formatter = CFDateFormatterCreate(NULL, locale, kCFDateFormatterNoStyle, kCFDateFormatterNoStyle);
	CFDateFormatterSetFormat(formatter, CFSTR("d. MMMM y HH:mm"));
	if (zone != NULL) {
		CFDateFormatterSetProperty(formatter, kCFDateFormatterTimeZone, zone);
	}
	CFStringRef string = CFDateFormatterCreateStringWithAbsoluteTime(NULL, formatter, 0);
	CFStringGetCString(string, date, sizeof(date), kCFStringEncodingUTF8);
	bool dates = zone != NULL && strcmp(date, "1. Januar 2001 01:00") == 0;

	/* A run loop that receives a Mach message */
	bool loops = false;
	CFMachPortContext context = { .info = &loops };
	CFMachPortRef port = CFMachPortCreate(NULL, receive, &context, NULL);
	CFRunLoopAddSource(CFRunLoopGetCurrent(), CFMachPortCreateRunLoopSource(NULL, port, 0), kCFRunLoopDefaultMode);
	mach_msg_header_t message = {
		.msgh_bits = MACH_MSGH_BITS(MACH_MSG_TYPE_MAKE_SEND, 0),
		.msgh_size = sizeof(message),
		.msgh_remote_port = CFMachPortGetPort(port),
		.msgh_id = 42,
	};
	mach_msg(&message, MACH_SEND_MSG, sizeof(message), 0, MACH_PORT_NULL, MACH_MSG_TIMEOUT_NONE, MACH_PORT_NULL);
	CFRunLoopRunInMode(kCFRunLoopDefaultMode, 5, false);

	char text[] = "gr\xfc\xdf", converted[16] = "", *in = text, *out = converted;
	size_t in_left = strlen(text), out_left = sizeof(converted) - 1;
	iconv_t conversion = iconv_open("UTF-8", "ISO-8859-1");
	bool encodings = conversion != (iconv_t)-1 && iconv(conversion, &in, &in_left, &out, &out_left) == 0 &&
			strcmp(converted, "gr\u00fc\u00df") == 0;

	printf("CoreFoundation: property lists %s, dates %s (%s), run loops %s, encodings %s\n", lists ? "work" : "fail",
			dates ? "work" : "fail", date, loops ? "work" : "fail", encodings ? "work" : "fail");
	return !(lists && dates && loops && encodings);
}
