// Only for evdev.c: describes each input device below kern.evdev.input, for programs that may not open it.
#pragma once

#include "nodes.h"

#undef SYSCTL_ADD_NODE_WITH_LABEL
#undef SYSCTL_ADD_STRING
#undef SYSCTL_ADD_STRUCT
#undef SYSCTL_ADD_OPAQUE
#undef SYSCTL_ADD_U64
#define SYSCTL_ADD_NODE_WITH_LABEL(device, parent, number, name, ...) \
	(node_introduce(device, &node_inputs, name), NULL)
#define SYSCTL_ADD_STRING(device, parent, number, name, access, data, ...) node_describe(device, name, data, 0)
#define SYSCTL_ADD_STRUCT(device, parent, number, name, access, data, type, ...) \
	node_describe(device, name, data, sizeof(struct type))
#define SYSCTL_ADD_OPAQUE(device, parent, number, name, access, data, size, ...) node_describe(device, name, data, size)
#define SYSCTL_ADD_U64(device, parent, number, name, access, data, ...) node_describe(device, name, data, sizeof(*(data)))
#define sysctl_ctx_free(device) node_forget(device)
