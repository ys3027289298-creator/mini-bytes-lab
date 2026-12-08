#include "framesplit.h"

size_t split_frames(const uint8_t *in, size_t n, size_t *offsets, size_t *lens, size_t max) {
    size_t cnt = 0, start = 0;
    for (size_t i = 0; i < n; i++) {
        if (in[i] == 0x00) {
            if (i + 1 < n && in[i + 1] == 0x00) {
                if (cnt < max) {
                    offsets[cnt] = start;
                    lens[cnt] = i - start;
                    cnt++;
                }
                i++;
                start = i + 1;
            }
        }
    }
    return cnt;
}
