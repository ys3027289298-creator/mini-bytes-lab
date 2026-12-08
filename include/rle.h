#include <stdint.h>
#include <stddef.h>

/* 游程编码：连续相同字节压成 [count][byte]，count 上限 255 */
size_t rle_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);

/* 解出来多少字节，返回实际写出数，-1 表示输入坏了 */
long rle_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap);
