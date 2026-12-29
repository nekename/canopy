#pragma once
#include <sys/endian.h>
#define get_unaligned_be32(data) be32dec(data)
