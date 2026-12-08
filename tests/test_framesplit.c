#include <assert.h>
#include <stdio.h>
#include "framesplit.h"

int main(void) {
    /* "ab\0\0" + "cd\0\0" */
    uint8_t in[] = {'a','b',0,0,'c','d',0,0};
    size_t off[8], len[8];
    size_t n = split_frames(in, 8, off, len, 8);
    assert(n == 2);
    assert(off[0] == 0 && len[0] == 2);
    assert(off[1] == 4 && len[1] == 2);
    /* 没结尾的分隔符不算一帧 */
    assert(split_frames(in, 7, off, len, 8) == 1);
    printf("PASS framesplit\n");
    return 0;
}
