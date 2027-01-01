// XNU's function, which inverts the checksum before and after
#pragma once

uint32_t crc32(uint32_t crc, const void *data, size_t size);
#define crc32_raw(data, size, crc) (~crc32(~(crc), data, size))
