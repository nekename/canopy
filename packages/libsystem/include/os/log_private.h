/* The part of libsystem_trace's private interface that Apple's open source uses. */
#pragma once
#include <mach/mach.h>
#include <os/log.h>
#include <string.h>

#define OS_LOG_F_SEND 0x1
#define OS_LOG_F_COMPOSE 0x2

typedef struct os_log_pack_s os_log_pack_s;

__BEGIN_DECLS
char *os_log_send_and_compose(uint32_t flags, const char **format_out, char *buf, size_t size,
		os_log_t log, os_log_type_t type, const char *format, ...) __attribute__((format(printf, 7, 8)));
void os_log_with_args_4syslog(os_log_t log, os_log_type_t type, const char *format, va_list args, void *addr);
__END_DECLS
