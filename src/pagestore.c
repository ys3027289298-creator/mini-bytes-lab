#include "pagestore.h"

#include <string.h>

int pagestore_init(pagestore_t *ps, uint64_t page_size, uint32_t hdr_len) {
    if (page_size < PAGESTORE_PAGE_MIN || page_size > PAGESTORE_PAGE_MAX) return 0;
    if (hdr_len > PAGESTORE_HDR_MAX) return 0;
    ps->page_size = page_size;
    ps->hdr_len = hdr_len;
    return 1;
}

static uint64_t cap_of(uint64_t avail, uint32_t rec_len) {
    if (rec_len == 0 || (uint64_t)rec_len > avail) return 0;
    return avail / rec_len;
}

uint64_t pagestore_capacity(const pagestore_t *ps, uint32_t rec_len) {
    return cap_of(ps->page_size - ps->hdr_len, rec_len);
}

uint64_t pagestore_capacity_full(const pagestore_t *ps, uint32_t rec_len) {
    return cap_of(ps->page_size, rec_len);
}

int pagestore_off(const pagestore_t *ps, uint64_t page_no, uint64_t rec_idx,
                  uint32_t rec_len, uint64_t *off) {
    uint64_t in_page = page_no == 0 ? ps->hdr_len : 0;
    uint64_t cap = cap_of(ps->page_size - in_page, rec_len);
    if (cap == 0 || rec_idx >= cap) return 0;
    *off = page_no * ps->page_size + in_page + rec_idx * (uint64_t)rec_len;
    return 1;
}

size_t pagestore_write_hdr(const pagestore_t *ps, uint8_t *page0, const uint8_t *hdr) {
    if (ps->hdr_len == 0) return 0;
    /* hdr_len <= 1024 远小于 page_size，写不出第一页，更碰不到记录区 */
    memcpy(page0, hdr, ps->hdr_len);
    return ps->hdr_len;
}

int pagestore_shift_records(const pagestore_t *ps, uint8_t *page0,
                            uint32_t old_hdr_len, size_t used) {
    if (old_hdr_len > PAGESTORE_HDR_MAX) return 0;
    if ((uint64_t)ps->hdr_len + used > ps->page_size) return 0;
    if (ps->hdr_len != old_hdr_len && used > 0)
        memmove(page0 + ps->hdr_len, page0 + old_hdr_len, used);
    return 1;
}
