#include "pagestore.h"

#include <string.h>

static void put_u32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v >> 24);
    p[1] = (uint8_t)(v >> 16);
    p[2] = (uint8_t)(v >> 8);
    p[3] = (uint8_t)v;
}

static uint32_t get_u32(const uint8_t *p) {
    return ((uint32_t)p[0] << 24) | ((uint32_t)p[1] << 16)
         | ((uint32_t)p[2] << 8) | (uint32_t)p[3];
}

void pagestore_init(pagestore_t *ps, uint8_t *pages, size_t page_size,
                    size_t n_pages, size_t *used) {
    ps->pages = pages;
    ps->page_size = page_size;
    ps->n_pages = n_pages;
    ps->hdr_len = 0;
    ps->used = used;
    ps->cur = 0;
    for (size_t i = 0; i < n_pages; i++) used[i] = 0;
    put_u32(pages, 0);
}

size_t pagestore_data_start(const pagestore_t *ps, size_t page_idx) {
    if (page_idx == 0) return PAGESTORE_HDR_LEN_SIZE + ps->hdr_len;
    return 0;
}

int pagestore_set_header(pagestore_t *ps, const uint8_t *hdr, uint32_t len) {
    if (len > PAGESTORE_HDR_MAX) return 0;
    size_t old_start = PAGESTORE_HDR_LEN_SIZE + ps->hdr_len;
    size_t new_start = PAGESTORE_HDR_LEN_SIZE + (size_t)len;
    /* 先验证再动手：页头加第 1 页已有记录必须放得下，放不下就整体不动，
     * 页头永远到不了第 2 页，也盖不掉任何记录 */
    if (new_start + ps->used[0] > ps->page_size) return 0;
    uint8_t *p0 = ps->pages;
    if (new_start != old_start && ps->used[0] > 0)
        memmove(p0 + new_start, p0 + old_start, ps->used[0]);
    if (len > 0) memcpy(p0 + PAGESTORE_HDR_LEN_SIZE, hdr, len);
    put_u32(p0, len);
    ps->hdr_len = len;
    return 1;
}

void pagestore_header(const pagestore_t *ps, const uint8_t **hdr, uint32_t *len) {
    *hdr = ps->pages + PAGESTORE_HDR_LEN_SIZE;
    *len = ps->hdr_len;
}

int pagestore_append(pagestore_t *ps, const uint8_t *rec, uint32_t len) {
    if ((size_t)len + 4 > ps->page_size) return 0; /* 空页都放不下 */
    for (;;) {
        if (ps->cur >= ps->n_pages) return 0;
        size_t start = pagestore_data_start(ps, ps->cur);
        size_t room = ps->page_size - start;
        if (ps->used[ps->cur] + (size_t)len + 4 <= room) {
            uint8_t *p = ps->pages + ps->cur * ps->page_size
                       + start + ps->used[ps->cur];
            put_u32(p, len);
            if (len > 0) memcpy(p + 4, rec, len);
            ps->used[ps->cur] += (size_t)len + 4;
            return 1;
        }
        ps->cur++;
    }
}

void pagestore_iter_begin(const pagestore_t *ps, pagestore_iter_t *it) {
    (void)ps;
    it->page = 0;
    it->off = 0;
}

int pagestore_iter_next(const pagestore_t *ps, pagestore_iter_t *it,
                        const uint8_t **rec, uint32_t *len) {
    while (it->page < ps->n_pages) {
        size_t start = pagestore_data_start(ps, it->page);
        size_t end = start + ps->used[it->page];
        if (it->off < start) it->off = start;
        if (it->off + 4 <= end) {
            const uint8_t *p = ps->pages + it->page * ps->page_size + it->off;
            uint32_t n = get_u32(p);
            if (it->off + 4 + (size_t)n > end) return 0; /* 数据损坏 */
            *rec = p + 4;
            *len = n;
            it->off += 4 + (size_t)n;
            return 1;
        }
        it->page++;
        it->off = 0;
    }
    return 0;
}
