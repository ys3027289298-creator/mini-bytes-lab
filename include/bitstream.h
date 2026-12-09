#include <stdint.h>
#include <stddef.h>

/* 位写入器：按位追加，低位在前（LSB-first），满了返回 0，不受精确对齐限制 */
typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t bits;
} bitwriter_t;

void bw_init(bitwriter_t *w, uint8_t *buf, size_t cap);

/* 追加 v 的低 n 位（1<=n<=64），成功返回 1，容量不足或参数非法返回 0 */
int bw_put(bitwriter_t *w, uint64_t v, int n);

size_t bw_bytes(const bitwriter_t *w);
