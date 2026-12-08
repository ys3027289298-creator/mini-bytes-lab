#include "dictcodec.h"
#include <string.h>

size_t dict_encode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    uint8_t dict[16][4];
    int nd = 0;
    size_t o = 0, i = 0;
    if (o + 2 > cap) return 0;
    out[o++] = (uint8_t)0xfe; /* 头：字典开始 */
    while (i + 4 <= n) {
        int found = -1;
        for (int k = 0; k < nd; k++)
            if (!memcmp(dict[k], in + i, 4)) { found = k; break; }
        if (found < 0 && nd < 16) {
            memcpy(dict[nd], in + i, 4);
            found = nd++;
            /* 字面量：0xff 加 4 字节 */
            if (o + 5 > cap) return 0;
            out[o++] = 0xff;
            memcpy(out + o, in + i, 4);
            o += 4;
        } else if (found >= 0) {
            if (o + 1 > cap) return 0;
            out[o++] = (uint8_t)found;
        } else {
            if (o + 5 > cap) return 0;
            out[o++] = 0xff;
            memcpy(out + o, in + i, 4);
            o += 4;
        }
        i += 4;
    }
    return o;
}

long dict_decode(const uint8_t *in, size_t n, uint8_t *out, size_t cap) {
    if (n < 1 || in[0] != 0xfe) return -1;
    uint8_t dict[16][4];
    int nd = 0;
    size_t o = 0, i = 1;
    while (i < n) {
        uint8_t c = in[i++];
        if (c == 0xff) {
            if (i + 4 > n) return -1;
            if (nd >= 16) return -1;
            memcpy(dict[nd], in + i, 4);
            nd++;
            if (o + 4 > cap) return -1;
            memcpy(out + o, in + i, 4);
            o += 4;
            i += 4;
        } else {
            if (c >= nd) return -1; /* 引用了不存在的字典项 */
            if (o + 4 > cap) return -1;
            memcpy(out + o, dict[c], 4);
            o += 4;
        }
    }
    return (long)o;
}
