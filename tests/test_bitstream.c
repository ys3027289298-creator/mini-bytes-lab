#include <assert.h>
#include <stdio.h>
#include <stdint.h>
#include "bitstream.h"

int main(void) {
    uint8_t buf[4];
    bitwriter_t w;
    bw_init(&w, buf, sizeof buf);
    assert(bw_put(&w, 5, 4) == 1);
    assert(bw_put(&w, 0xa, 4) == 1);
    assert(buf[0] == 0xa5);
    assert(bw_bytes(&w) == 1);
    bw_init(&w, buf, 1);
    assert(bw_put(&w, 1, 9) == 0); /* 装不下 */

    /* 跨字节：4 位 + 5 位 = 9 位，第二个字段被字节边界切开。
     * 先写 0xA 到 bit0..3；0x1F 从 bit4 起：低 4 位 (0xF) 进首字节
     * bit4..7，最高位进次字节 bit0（高位在前接续）。 */
    uint8_t cross[2] = {0, 0};
    bw_init(&w, cross, sizeof cross);
    assert(bw_put(&w, 0xa, 4) == 1);
    assert(bw_put(&w, 0x1f, 5) == 1);
    assert(w.bits == 9);
    assert(cross[0] == (uint8_t)(0xa | (0xf << 4)));
    assert(cross[1] == (uint8_t)(0x1f >> 4));

    /* 64 位满宽：掩码边界不能丢最高位 */
    uint8_t big[9];
    bw_init(&w, big, sizeof big);
    uint64_t full = UINT64_C(0xDEADBEEFCAFEBABE);
    assert(bw_put(&w, full, 64) == 1);
    assert(w.bits == 64 && bw_bytes(&w) == 8);
    for (int i = 0; i < 8; i++)
        assert(big[i] == (uint8_t)(full >> (i * 8)));

    /* 容量按整字节核算，多 1 位也要失败 */
    uint8_t one[1];
    bw_init(&w, one, 1);
    assert(bw_put(&w, 0, 8) == 1);
    bw_init(&w, one, 1);
    assert(bw_put(&w, 0, 9) == 0);

    /* 非法参数 */
    bw_init(&w, big, sizeof big);
    assert(bw_put(&w, 1, 0) == 0);
    assert(bw_put(&w, 1, 65) == 0);

    printf("PASS bitwriter\n");
    return 0;
}
