#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "crc32.h"

int main(void) {
    assert(crc32_of((const uint8_t *)"", 0, 0) == 0);
    assert(crc32_of((const uint8_t *)"123456789", 9, 0) == 0xCBF43926u);
    /* 分两段算和一次算必须一样 */
    uint32_t a = crc32_of((const uint8_t *)"123456789", 9, 0);
    uint32_t b = crc32_of((const uint8_t *)"6789", 4, crc32_of((const uint8_t *)"12345", 5, 0));
    assert(a == b);
    printf("PASS crc32\n");
    return 0;
}
