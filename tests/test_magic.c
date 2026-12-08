#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "magic.h"

int main(void) {
    assert(magic_probe((const uint8_t *)"\x89PNG", 4) == FMT_PNG);
    assert(magic_probe((const uint8_t *)"\x1f\x8b\x08\x00", 4) == FMT_GZIP);
    assert(magic_probe((const uint8_t *)"PK\x03\x04", 4) == FMT_ZIP);
    assert(magic_probe((const uint8_t *)"abcd", 4) == FMT_UNKNOWN);
    assert(magic_probe((const uint8_t *)"a", 1) == FMT_SHORT); /* 太短不算 unknown */
    assert(!strcmp(magic_name(FMT_PNG), "png"));
    printf("PASS magic\n");
    return 0;
}
