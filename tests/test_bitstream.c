#include <assert.h>
#include <stdio.h>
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
    printf("PASS bitwriter\n");
    return 0;
}
