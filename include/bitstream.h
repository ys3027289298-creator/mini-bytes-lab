#include <stdint.h>
#include <stddef.h>

/* 位写入器：按位追加，满了返回 0，不受精确对齐限制 */
typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t bits;
} bitwriter_t;

void bw_init(bitwriter_t *w, uint8_t *buf, size_t cap);
int bw_put(bitwriter_t *w, uint32_t v, int n);
size_t bw_bytes(const bitwriter_t *w);
