#include <stdint.h>
#include <stddef.h>

/* LEB128 无符号变长整数：解出来多少字节就前进多少 */
int varint_decode(const uint8_t *buf, size_t len, uint64_t *out, size_t *used);

/* 编码进 buf，返回写入字节数，空间不够返回 0 */
size_t varint_encode(uint64_t v, uint8_t *buf, size_t cap);
