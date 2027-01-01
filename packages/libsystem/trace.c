/* What Apple's libsystem_trace has and PureDarwin's lacks. */
#include <os/log_private.h>
#include <stdio.h>

extern void os_log_with_args(os_log_t log, os_log_type_t type, const char *format, va_list args, void *addr);

char *
os_log_send_and_compose(uint32_t flags, const char **format_out, char *buf, size_t size,
		os_log_t log, os_log_type_t type, const char *format, ...)
{
	va_list args;
	va_start(args, format);
	vsnprintf(buf, size, format, args);
	va_end(args);
	if (format_out) {
		*format_out = format;
	}
	if (flags & OS_LOG_F_SEND) {
		os_log_with_type(log, type, "%s", buf);
	}
	return buf;
}

void
os_log_with_args_4syslog(os_log_t log, os_log_type_t type, const char *format, va_list args, void *addr)
{
	os_log_with_args(log, type, format, args, addr);
}

/* What the macros of Apple's newer and older headers call */
os_log_t _os_log_create(void *image, const char *subsystem, const char *category) { return (os_log_create)(subsystem, category); }
#undef os_log_is_enabled
#undef os_log_is_debug_enabled
bool os_log_is_enabled(os_log_t log) { return os_log_type_enabled(log, OS_LOG_TYPE_DEFAULT); }
bool os_log_is_debug_enabled(os_log_t log) { return os_log_type_enabled(log, OS_LOG_TYPE_DEBUG); }
