/* Darwin definitions missing on Linux hosts, included ahead of Apple's build-time tools. */
#pragma once

#include <bsd/stdlib.h>
#include <bsd/unistd.h>

/* cctools-port's Mach headers only define this for x86 and PowerPC. */
#if defined(__aarch64__)
#define THREAD_STATE_MAX 1296
#endif
