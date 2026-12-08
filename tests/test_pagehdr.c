#include <assert.h>
#include <stdio.h>
#include "pagehdr.h"

int main(void) {
    pagehdr_t h = {0x5041, 2, 7, 16}, back;
    uint8_t buf[8];
    assert(pagehdr_write(&h, buf, sizeof buf) == 8);
    assert(pagehdr_parse(buf, 8, &back) == 1);
    assert(back.magic == 0x5041 && back.version == 2 && back.payload == 16);
    assert(pagehdr_valid(&back, 24) == 1);
    assert(pagehdr_valid(&back, 25) == 0); /* 长度对不上 */
    back.magic = 0x1111;
    assert(pagehdr_valid(&back, 24) == 0);
    assert(pagehdr_parse(buf, 7, &back) == 0); /* 不够 8 字节 */
    printf("PASS pagehdr\n");
    return 0;
}
