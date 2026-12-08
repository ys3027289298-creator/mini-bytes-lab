#include "varint.h"

int varint_decode(const uint8_t *buf, size_t len, uint64_t *out, size_t *used) {
    uint64_t v = 0;
    size_t i = 0;
    int shift = 0;
    while (i < len && i < 10) {
        uint8_t b = buf[i++];
        v |= (uint64_t)(b & 0x7f) << shift;
        if (!(b & 0x80)) { *out = v; *used = i; return 1; }
        shift += 7;
    }
    return 0; /* 截断或溢出 */
}

size_t varint_encode(uint64_t v, uint8_t *buf, size_t cap) {
    size_t i = 0;
    do {
        if (i >= cap) return 0;
        uint8_t b = (uint8_t)(v & 0x7f);
        v >>= 7;
        buf[i++] = v ? (uint8_t)(b | 0x80) : b;
    } while (v);
    return i;
}
