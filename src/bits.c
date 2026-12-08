#include "bits.h"

void br_init(bitreader_t *r, const uint8_t *buf, size_t len) {
    r->buf = buf;
    r->len = len;
    r->pos = 0;
}

int br_read(bitreader_t *r, int n, uint32_t *out) {
    if (n <= 0 || n > 32) return 0;
    if (r->pos + (size_t)n > r->len * 8) return 0;
    uint32_t v = 0;
    for (int i = 0; i < n; i++) {
        size_t bit = r->pos + (size_t)i;
        uint32_t b = (r->buf[bit / 8] >> (bit % 8)) & 1u;
        v |= b << i;
    }
    r->pos += (size_t)n;
    *out = v;
    return 1;
}
