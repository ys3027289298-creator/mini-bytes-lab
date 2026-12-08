#include "magic.h"
#include <string.h>

fmt_t magic_probe(const uint8_t *buf, size_t len) {
    if (len < 4) return FMT_SHORT;
    if (!memcmp(buf, "\x89PNG", 4)) return FMT_PNG;
    if (len >= 2 && buf[0] == 0x1f && buf[1] == 0x8b) return FMT_GZIP;
    if (len >= 4 && buf[0] == 'P' && buf[1] == 'K') return FMT_ZIP;
    return FMT_UNKNOWN;
}

const char *magic_name(fmt_t f) {
    switch (f) {
    case FMT_PNG: return "png";
    case FMT_GZIP: return "gzip";
    case FMT_ZIP: return "zip";
    case FMT_SHORT: return "short";
    default: return "unknown";
    }
}
