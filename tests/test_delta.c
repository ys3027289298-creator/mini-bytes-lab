#include <assert.h>
#include <stdio.h>
#include "delta.h"

int main(void) {
    int64_t in[5] = {100, 105, 106, 200, 201};
    int64_t enc[5], dec[5];
    assert(delta_encode(in, 5, enc) == 5);
    assert(enc[0] == 100 && enc[1] == 5 && enc[2] == 1 && enc[3] == 94 && enc[4] == 1);
    assert(delta_decode(enc, 5, dec, 0) == 5);
    for (int i = 0; i < 5; i++) assert(dec[i] == in[i]);
    printf("PASS delta\n");
    return 0;
}
