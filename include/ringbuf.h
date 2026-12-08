#include <stdint.h>
#include <stddef.h>

/* 环形缓冲：写满了要拒绝而不是覆盖未读数据 */
typedef struct {
    uint8_t *buf;
    size_t cap;
    size_t r, w;
    int full;
} ring_t;

void ring_init(ring_t *b, uint8_t *mem, size_t cap);
size_t ring_write(ring_t *b, const uint8_t *src, size_t n);
size_t ring_read(ring_t *b, uint8_t *dst, size_t n);
size_t ring_used(const ring_t *b);
