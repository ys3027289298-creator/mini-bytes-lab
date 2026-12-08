#include "rle.h"

size_t rle_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    size_t o = 0, i = 0;
    while (i < n) {
        uint8_t cur = in[i];
        size_t run = 1;
        while (i + run < n && in[i + run] == cur && run < 255) run++;
        if (o + 2 > cap) return 0;
        out[o++] = (uint8_t)run;
        out[o++] = cur;
        i += run;
    }
    return o;
}

long rle_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    size_t o = 0;
    for (size_t i = 0; i + 1 < n; i += 2) {
        uint8_t run = in[i], val = in[i + 1];
        if (run == 0) return -1; /* 零长游程是坏的 */
        if (o + run > cap) return -1;
        for (uint8_t k = 0; k < run; k++) out[o++] = val;
    }
    if (n % 2) return -1; /* 尾部落单 */
    return (long)o;
}
