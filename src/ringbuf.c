#include "ringbuf.h"

void ring_init(ring_t *b, uint8_t *mem, size_t cap) {
    b->buf = mem; b->cap = cap; b->r = b->w = 0; b->full = 0;
}

size_t ring_used(const ring_t *b) {
    if (b->full) return b->cap;
    return (b->w + b->cap - b->r) % b->cap;
}

size_t ring_write(ring_t *b, const uint8_t *src, size_t n) {
    size_t wrote = 0;
    while (wrote < n && !b->full) {
        b->buf[b->w] = src[wrote++];
        b->w = (b->w + 1) % b->cap;
        if (b->w == b->r) b->full = 1;
    }
    return wrote;
}

size_t ring_read(ring_t *b, uint8_t *dst, size_t n) {
    size_t got = 0, used = ring_used(b);
    while (got < n && got < used) {
        dst[got++] = b->buf[b->r];
        b->r = (b->r + 1) % b->cap;
        b->full = 0;
    }
    return got;
}
