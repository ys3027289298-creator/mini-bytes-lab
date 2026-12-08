#include <assert.h>
#include <stdio.h>
#include "rle.h"

int main(void) {
    uint8_t in[] = {'a', 'a', 'a', 'b', 'b', 'c'};
    uint8_t enc[32], dec[32];
    size_t en = rle_encode(in, 6, enc, sizeof enc);
    assert(en == 6);
    long dn = rle_decode(enc, en, dec, sizeof dec);
    assert(dn == 6);
    for (int i = 0; i < 6; i++) assert(dec[i] == in[i]);
    /* 零长游程 */
    uint8_t bad[] = {0, 'a'};
    assert(rle_decode(bad, 2, dec, sizeof dec) == -1);
    /* 奇数长度 */
    uint8_t odd[] = {1, 'a', 2};
    assert(rle_decode(odd, 3, dec, sizeof dec) == -1);
    printf("PASS rle\n");
    return 0;
}
