#include "bitstream.h"

void bw_init(bitwriter_t *w, uint8_t *buf, size_t cap) {
    w->buf = buf;
    w->cap = cap;
    w->bits = 0;
}

int bw_put(bitwriter_t *w, uint32_t v, int n) {
    if (n <= 0 || n > 32) return 0;
    if ((w->bits + (size_t)n + 7) / 8 > w->cap) return 0;
    for (int i = 0; i < n; i++) {
        if (w->bits / 8 >= w->cap) return 0;
        if (w->bits % 8 == 0) w->buf[w->bits / 8] = 0;
        uint32_t b = (v >> i) & 1u;
        if (b) w->buf[w->bits / 8] |= (uint8_t)(1u << (w->bits % 8));
        w->bits++;
    }
    return 1;
}

size_t bw_bytes(const bitwriter_t *w) {
    return (w->bits + 7) / 8;
}
