#include <assert.h>
#include <stdio.h>
#include "varint.h"

int main(void) {
    uint8_t buf[16];
    uint64_t v;
    size_t n, used;

    n = varint_encode(300, buf, sizeof buf);
    assert(n == 2);
    assert(varint_decode(buf, n, &v, &used) == 1);
    assert(v == 300 && used == 2);

    n = varint_encode(0, buf, sizeof buf);
    assert(n == 1 && varint_decode(buf, n, &v, &used) == 1 && v == 0);

    n = varint_encode(300, buf, 1);
    assert(n == 0); /* 空间不够 */

    buf[0] = 0x80;
    assert(varint_decode(buf, 1, &v, &used) == 0); /* 截断 */

    printf("PASS varint\n");
    return 0;
}
