#include <assert.h>
#include <stdio.h>
#include "bits.h"

int main(void) {
    /* 0b1010_0101 -> 低四位 0101 */
    uint8_t buf[] = {0xa5};
    bitreader_t r;
    uint32_t v;
    br_init(&r, buf, 1);
    assert(br_read(&r, 4, &v) == 1 && v == 5);
    assert(br_read(&r, 4, &v) == 1 && v == 0xa);
    assert(br_read(&r, 1, &v) == 0); /* 越界 */
    br_init(&r, buf, 1);
    assert(br_read(&r, 9, &v) == 0);
    printf("PASS bits\n");
    return 0;
}
