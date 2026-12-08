#include <stdint.h>
#include <stddef.h>

/* 标准 CRC32，多项式 0xEDB88320 */
uint32_t crc32_of(const uint8_t *buf, size_t len, uint32_t seed);
