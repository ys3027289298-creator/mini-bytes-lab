#include <assert.h>
#include <stdio.h>
#include "lenpfx.h"

int main(void) {
    frame_t f;
    const uint8_t *body;
    size_t blen, used;
    /* 长度 3 + "abc" */
    uint8_t buf[] = {0, 0, 0, 3, 'a', 'b', 'c'};
    frame_reset(&f);
    assert(frame_feed(&f, buf, 2, &used, &body, &blen) == 0); /* 头没读全 */
    frame_reset(&f);
    assert(frame_feed(&f, buf, 7, &used, &body, &blen) == 1);
    assert(blen == 3 && used == 7);
    assert(body[0] == 'a' && body[2] == 'c');
    /* 超长长度被拒 */
    uint8_t bad[] = {0x7f, 0, 0, 0};
    frame_reset(&f);
    assert(frame_feed(&f, bad, 4, &used, &body, &blen) == -1);
    printf("PASS lenpfx\n");
    return 0;
}
