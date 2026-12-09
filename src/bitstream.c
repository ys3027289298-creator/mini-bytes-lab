#include "bitstream.h"

static uint64_t low_mask(int n) {
    /* n == 64 时 1ULL<<64 是未定义行为，单独处理 */
    return n == 64 ? ~(uint64_t)0 : ((1ULL << n) - 1ULL);
}

void bw_init(bitwriter_t *w, uint8_t *buf, size_t cap) {
    w->buf = buf;
    w->cap = cap;
    w->bits = 0;
}

int bw_put(bitwriter_t *w, uint64_t v, int n) {
    if (n <= 0 || n > 64) return 0;
    size_t need_bytes = (w->bits + (size_t)n + 7) / 8;
    if (need_bytes > w->cap) return 0;

    /* 与 br_read 完全对称：字段第 i 位落在流的第 bits+i 位，
     * 即目标字节的第 (bits%8) 位起。字段拆成至多两段写入相邻字节，
     * 跨字节时字段高位进入下一字节的低位（高位在前、低位在后接续）。 */
    v &= low_mask(n);
    size_t pos = w->bits;
    size_t old_bytes = (w->bits + 7) / 8;
    while (n > 0) {
        size_t byte = pos >> 3;
        int shift = (int)(pos & 7);
        int room = 8 - shift;
        int take = n < room ? n : room;
        uint64_t part_mask = (1ULL << take) - 1ULL;

        /* 进入一个此前未碰过的字节时先清零，与逐位版的初始语义一致；
         * 否则只清本次实际写入的 [shift, shift+take) 这一段——
         * 清场宽度必须和写入宽度相同，否则会抹掉同字节里尚未写的高位。 */
        if (byte >= old_bytes && shift == 0)
            w->buf[byte] = 0;
        else {
            /* 注意整数提升：必须先在 int 上取反再截断成 uint8_t，
             * 写成 ~(uint8_t)x 会带着高位补码位参与与运算。 */
            unsigned seg = (unsigned)(part_mask << shift);
            w->buf[byte] = (uint8_t)(w->buf[byte] & (unsigned char)~seg);
        }

        w->buf[byte] |= (uint8_t)((v & part_mask) << shift);

        v >>= take;
        pos += (size_t)take;
        n -= take;
    }
    w->bits = pos;
    return 1;
}

size_t bw_bytes(const bitwriter_t *w) {
    return (w->bits + 7) / 8;
}
