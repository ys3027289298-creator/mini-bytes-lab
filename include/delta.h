#include <stdint.h>
#include <stddef.h>

/* 差分编码：相邻值做差，用于单调递增序列 */
size_t delta_encode(const int64_t *in, size_t n, int64_t *out);
size_t delta_decode(const int64_t *in, size_t n, int64_t *out, int64_t base);
