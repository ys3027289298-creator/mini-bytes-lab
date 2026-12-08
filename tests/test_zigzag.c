#include <assert.h>
#include <stdio.h>
#include "zigzag.h"

int main(void) {
    assert(zigzag_encode(0) == 0);
    assert(zigzag_encode(-1) == 1);
    assert(zigzag_encode(1) == 2);
    assert(zigzag_encode(-2) == 3);
    assert(zigzag_decode(0) == 0);
    assert(zigzag_decode(1) == -1);
    assert(zigzag_decode(3) == -2);
    assert(zigzag_decode(zigzag_encode(-12345)) == -12345);
    printf("PASS zigzag\n");
    return 0;
}
