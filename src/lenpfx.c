#include "lenpfx.h"

void frame_reset(frame_t *f) {
    f->want = f->have = 0;
    f->got_head = 0;
}

int frame_feed(frame_t *f, const uint8_t *buf, size_t len, size_t *consumed,
               const uint8_t **body, size_t *blen) {
    (void)f->head;
    *consumed = 0;
    *body = 0;
    *blen = 0;
    if (len < 4u - (size_t)f->got_head) { f->got_head = 1; return 0; }
    if (!f->want) {
        uint32_t n = ((uint32_t)buf[0] << 24) | ((uint32_t)buf[1] << 16)
                   | ((uint32_t)buf[2] << 8) | (uint32_t)buf[3];
        if (n > 1u << 20) return -1; /* 长度离谱，拒绝 */
        f->want = n + 4;
        f->have = 0;
    }
    size_t avail = len;
    if (avail < f->want) { f->have = (uint32_t)avail; return 0; }
    *body = buf + 4;
    *blen = f->want - 4;
    *consumed = f->want;
    f->want = 0;
    f->got_head = 0;
    return 1;
}
