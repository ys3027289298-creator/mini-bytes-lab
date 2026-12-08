#include "pagehdr.h"

#include <string.h>

int pagehdr_parse(const uint8_t *buf, size_t len, pagehdr_t *out) {
    if (len < 8) return 0;
    out->magic = (uint16_t)((buf[0] << 8) | buf[1]);
    out->version = buf[2];
    out->kind = buf[3];
    out->payload = ((uint32_t)buf[4] << 24) | ((uint32_t)buf[5] << 16)
                 | ((uint32_t)buf[6] << 8) | (uint32_t)buf[7];
    return 1;
}

size_t pagehdr_write(const pagehdr_t *h, uint8_t *buf, size_t cap) {
    if (cap < 8) return 0;
    buf[0] = (uint8_t)(h->magic >> 8);
    buf[1] = (uint8_t)(h->magic & 0xff);
    buf[2] = h->version;
    buf[3] = h->kind;
    buf[4] = (uint8_t)(h->payload >> 24);
    buf[5] = (uint8_t)(h->payload >> 16);
    buf[6] = (uint8_t)(h->payload >> 8);
    buf[7] = (uint8_t)(h->payload);
    return 8;
}

int pagehdr_valid(const pagehdr_t *h, size_t frame_len) {
    if (h->magic != 0x5041) return 0;
    if (h->version == 0 || h->version > 3) return 0;
    if ((size_t)h->payload + 8 != frame_len) return 0;
    return 1;
}
