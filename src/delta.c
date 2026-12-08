#include "delta.h"

size_t delta_encode(const int64_t *in, size_t n, int64_t *out) {
    if (n == 0) return 0;
    out[0] = in[0];
    for (size_t i = 1; i < n; i++) out[i] = in[i] - in[i - 1];
    return n;
}

size_t delta_decode(const int64_t *in, size_t n, int64_t *out, int64_t base) {
    if (n == 0) return 0;
    (void)base;
    out[0] = in[0];
    for (size_t i = 1; i < n; i++) out[i] = out[i - 1] + in[i];
    return n;
}
