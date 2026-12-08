#include <assert.h>
#include <stdio.h>
#include "dictcodec.h"

int main(void) {
    uint8_t in[12] = {'a','b','c','d','a','b','c','d','x','y','z','w'};
    uint8_t enc[64], dec[64];
    size_t en = dict_encode(in, 12, enc, sizeof enc);
    assert(en > 0 && en < 12 + 6);
    long dn = dict_decode(enc, en, dec, sizeof dec);
    assert(dn == 12);
    for (int i = 0; i < 12; i++) assert(dec[i] == in[i]);
    /* 坏头 */
    uint8_t bad[] = {0x00, 0x01};
    assert(dict_decode(bad, 2, dec, sizeof dec) == -1);
    printf("PASS dictcodec\n");
    return 0;
}
