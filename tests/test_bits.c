#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "bits.h"

int main(void) {
    /* 0b1010_0101 -> 低四位 0101 */
    uint8_t buf[] = {0xa5};
    bitreader_t r;
    uint64_t v;
    br_init(&r, buf, 1);
    assert(br_read(&r, 4, &v) == 1 && v == 5);
    assert(br_read(&r, 4, &v) == 1 && v == 0xa);
    assert(br_read(&r, 1, &v) == 0); /* 越界 */
    br_init(&r, buf, 1);
    assert(br_read(&r, 9, &v) == 0);

    /* 跨字节：buf=0xA5 0x3C，从第 3 位起读 8 位
     * 首字节 bit3..7 作字段低 5 位，次字节 bit0..2 作字段高 3 位 */
    uint8_t two[] = {0xa5, 0x3c};
    br_init(&r, two, 2);
    uint64_t skip;
    assert(br_read(&r, 3, &skip) == 1 && skip == 5); /* 先读 3 位偏移 */
    assert(br_read(&r, 8, &v) == 1);
    assert(v == (uint64_t)(((0xa5u >> 3) & 0x1fu) | ((0x3cu & 0x7u) << 5)));
    assert(v == 0x94);
    assert(r.pos == 11); /* 读掉的位数 == 读的位数之和 */

    /* 64 位宽、非零起始偏移，触及 n==64 的掩码边界 */
    uint8_t big[16] = {0};
    for (int i = 0; i < 16; i++) big[i] = (uint8_t)(i * 17 + 1);
    br_init(&r, big, sizeof big);
    assert(br_read(&r, 4, &skip) == 1);
    uint64_t lo = 0;
    for (int i = 0; i < 8; i++) lo |= (uint64_t)big[i] << (i * 8);
    uint64_t want64 = (lo >> 4) | ((uint64_t)big[8] << 60);
    assert(br_read(&r, 64, &v) == 1);
    assert(r.pos == 68 && v == want64);

    /* peek 不推进游标 */
    br_init(&r, two, 2);
    uint64_t p1, p2;
    assert(br_peek(&r, 7, &p1) == 1 && r.pos == 0);
    assert(br_peek(&r, 7, &p2) == 1 && p1 == p2);
    assert(br_read(&r, 7, &v) == 1 && v == p1);
    assert(r.pos == 7);

    /* 非法参数 */
    br_init(&r, big, sizeof big);
    assert(br_read(&r, 0, &v) == 0);
    assert(br_read(&r, 65, &v) == 0);

    printf("PASS bits\n");
    return 0;
}
