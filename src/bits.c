#include "bits.h"

/* 小端拼装一个 64 位字：buf 起点可能非对齐，逐字节加载既安全又不依赖
 * 机器字节序。流尾不足 8 字节时用零补齐——真正的越界由调用前的位数
 * 检查拦截。 */
static uint64_t load64_le(const uint8_t *p, size_t avail) {
    uint64_t x = 0;
    size_t take = avail < 8 ? avail : 8;
    for (size_t i = 0; i < take; i++)
        x |= (uint64_t)p[i] << (i * 8);
    return x;
}

static uint64_t low_mask(int n) {
    /* n == 64 时 1ULL<<64 是未定义行为，单独处理 */
    return n == 64 ? ~(uint64_t)0 : ((1ULL << n) - 1ULL);
}

void br_init(bitreader_t *r, const uint8_t *buf, size_t len) {
    r->buf = buf;
    r->len = len;
    r->pos = 0;
}

int br_peek(const bitreader_t *r, int n, uint64_t *out) {
    if (n <= 0 || n > 64) return 0;
    if (r->pos + (size_t)n > r->len * 8) return 0;

    size_t byte = r->pos >> 3;
    int shift = (int)(r->pos & 7);

    /* 对齐起始（shift==0）：字段至多占 8 字节，一个字装得下。
     * 不对齐起始：n+shift 最多 71 位、横跨 9 字节，必须把第 9 字节
     * 放进第二个 64 位字再拼——只取 8 字节会把末字节高位读丢，
     * 而对第 9 字节直接 <<64 又是移位未定义行为（跨字节"差一位"根因）。 */
    uint64_t lo = load64_le(r->buf + byte, r->len - byte);
    uint64_t x = lo;
    if (shift != 0) {
        uint64_t hi = load64_le(r->buf + byte + 8,
                                r->len - byte > 8 ? r->len - byte - 8 : 0);
        x = (lo >> shift) | (hi << (64 - shift));
    }

    *out = x & low_mask(n);
    return 1;
}

int br_read(bitreader_t *r, int n, uint64_t *out) {
    if (!br_peek(r, n, out)) return 0;
    r->pos += (size_t)n;
    return 1;
}
