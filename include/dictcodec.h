#include <stdint.h>
#include <stddef.h>

/* 字典压缩：把重复出现的 4 字节串记成索引，索引 0 到 15 */
size_t dict_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);

/* 解回来，返回字节数，坏输入返回 -1 */
long dict_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);
