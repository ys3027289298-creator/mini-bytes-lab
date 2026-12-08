#include <assert.h>
#include <stdio.h>
#include "ringbuf.h"

int main(void) {
    uint8_t mem[4];
    ring_t b;
    ring_init(&b, mem, 4);
    assert(ring_write(&b, (const uint8_t *)"abcde", 5) == 4); /* 只写了 4 */
    assert(ring_used(&b) == 4);
    uint8_t out[8];
    assert(ring_read(&b, out, 2) == 2);
    assert(out[0] == 'a' && out[1] == 'b');
    assert(ring_used(&b) == 2);
    assert(ring_write(&b, (const uint8_t *)"xy", 2) == 2);
    assert(ring_used(&b) == 4);
    printf("PASS ringbuf\n");
    return 0;
}
