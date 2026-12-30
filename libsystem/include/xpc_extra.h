/* Used by Libnotify and syslog. Event publishers belong to notifyd, which does not run on this libxpc. */
#ifndef CANOPY_XPC_EXTRA
#define CANOPY_XPC_EXTRA
#include <errno.h>
#include <stdbool.h>
#include <mach/message.h>
#define XPC_PIPE_PRIVILEGED (1 << 1)
#define XPC_PIPE_USE_SYNC_IPC_OVERRIDE (1 << 2)
xpc_object_t xpc_copy_entitlement_for_token(const char *key, audit_token_t *token);
typedef void *xpc_event_publisher_t;
typedef char event_name_t[64];
#define xpc_event_publisher_fire_noboost(publisher, token, payload) 0
#define xpc_get_service_identifier_for_token(token, name) false
#endif
