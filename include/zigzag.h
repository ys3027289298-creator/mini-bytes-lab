#include <stdint.h>
#include <stddef.h>

/* ZigZag：有符号映射到无符号，负数和正数交替 */
uint64_t zigzag_encode(int64_t v);
int64_t zigzag_decode(uint64_t v);
