#define _POSIX_C_SOURCE 199309L /* clock_gettime */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pagestore.h"

#define REC 4096u /* 记录定长 4KiB */

static uint64_t now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ull + (uint64_t)ts.tv_nsec;
}

/* 往 buf 里按布局写满 n_pages 页记录，返回写出的条数 */
static uint64_t fill_pages(const pagestore_t *ps, uint8_t *buf, uint64_t n_pages) {
    uint64_t seq = 0, off;
    for (uint64_t p = 0; p < n_pages; p++) {
        uint64_t cap = p == 0 ? pagestore_capacity(ps, REC)
                              : pagestore_capacity_full(ps, REC);
        for (uint64_t i = 0; i < cap; i++) {
            assert(pagestore_off(ps, p, i, REC, &off) == 1);
            memset(buf + off, (uint8_t)(seq * 2654435761ull >> 56), REC);
            memcpy(buf + off, &seq, 8); /* 记录编号开头 */
            seq++;
        }
        /* 容量之外一条都放不下 */
        assert(pagestore_off(ps, p, cap, REC, &off) == 0);
    }
    return seq;
}

/* 逐条读回校验前 expect 条，返回读出的条数 */
static uint64_t check_pages(const pagestore_t *ps, const uint8_t *buf, uint64_t n_pages,
                            uint64_t expect) {
    uint64_t seq = 0, off;
    for (uint64_t p = 0; p < n_pages && seq < expect; p++) {
        uint64_t cap = p == 0 ? pagestore_capacity(ps, REC)
                              : pagestore_capacity_full(ps, REC);
        for (uint64_t i = 0; i < cap && seq < expect; i++) {
            uint64_t got;
            uint8_t want;
            assert(pagestore_off(ps, p, i, REC, &off) == 1);
            memcpy(&got, buf + off, 8);
            want = (uint8_t)(seq * 2654435761ull >> 56);
            assert(got == seq);                      /* 内容对得上，第一条也在 */
            assert(buf[off + REC / 2] == want);      /* 中间没被踩 */
            assert(buf[off + REC - 1] == want);      /* 末尾没被下一页踩 */
            seq++;
        }
    }
    return seq;
}

int main(void) {
    pagestore_t ps;
    uint64_t off;

    /* 参数边界 */
    assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, 0) == 1);
    assert(pagestore_init(&ps, PAGESTORE_PAGE_MAX, PAGESTORE_HDR_MAX) == 1);
    assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN - 1, 0) == 0);
    assert(pagestore_init(&ps, PAGESTORE_PAGE_MAX + 1, 0) == 0);
    assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, PAGESTORE_HDR_MAX + 1) == 0);

    /* 页头长度 0..1024 每一档：页头只在第一页内、记录紧跟页头、
     * 页头变长记录后挪、最后一条不越界、第二页从页首开始 */
    for (uint32_t h = 0; h <= PAGESTORE_HDR_MAX; h++) {
        assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, h) == 1);
        uint64_t cap = pagestore_capacity(&ps, REC);
        assert(cap == (PAGESTORE_PAGE_MIN - h) / REC); /* 条数账平 */
        assert(pagestore_off(&ps, 0, 0, REC, &off) == 1);
        assert(off == h);                              /* 记录区起点 == 页头末尾 */
        assert(pagestore_off(&ps, 0, cap - 1, REC, &off) == 1);
        assert(off + REC <= PAGESTORE_PAGE_MIN);       /* 第一页最后一条不出页 */
        assert(pagestore_off(&ps, 1, 0, REC, &off) == 1);
        assert(off == PAGESTORE_PAGE_MIN);             /* 第二页从页首开始 */
        if (h > 0) {
            pagestore_t prev;
            uint64_t before, after;
            assert(pagestore_init(&prev, PAGESTORE_PAGE_MIN, h - 1) == 1);
            assert(pagestore_off(&prev, 0, 0, REC, &before) == 1);
            assert(pagestore_off(&ps, 0, 0, REC, &after) == 1);
            assert(after == before + 1);               /* 页头长一字节，记录挪一字节 */
        }
    }

    /* 页大小 4MiB..64MiB 每 1MiB 一档 × 一百万页：每页第一条都在本页内、
     * 页头之后，上一页最后一条不被本页踩 */
    for (uint64_t psz = PAGESTORE_PAGE_MIN; psz <= PAGESTORE_PAGE_MAX; psz += 1ull << 20) {
        assert(pagestore_init(&ps, psz, PAGESTORE_HDR_MAX) == 1);
        uint64_t cap0 = pagestore_capacity(&ps, REC);
        uint64_t capf = pagestore_capacity_full(&ps, REC);
        for (uint64_t p = 0; p < 1000000; p++) {
            uint64_t base = p * psz, first, last;
            uint64_t cap = p == 0 ? cap0 : capf;
            assert(pagestore_off(&ps, p, 0, REC, &first) == 1);
            assert(first == base + (p == 0 ? PAGESTORE_HDR_MAX : 0));
            assert(pagestore_off(&ps, p, cap - 1, REC, &last) == 1);
            assert(last + REC <= base + psz);          /* 最后一条不越页 */
            assert(pagestore_off(&ps, p, cap, REC, &last) == 0);
        }
    }

    /* 端到端：真实缓冲，先写记录再写页头（最危险的顺序），一条不少 */
    {
        const uint32_t hdrs[] = {0, 1, 15, 16, 17, 255, 512, 1023, 1024};
        uint8_t hdr[PAGESTORE_HDR_MAX];
        for (size_t i = 0; i < sizeof hdr; i++) hdr[i] = (uint8_t)(i * 31u + 7u);
        uint8_t *buf = malloc(3 * (size_t)PAGESTORE_PAGE_MIN);
        assert(buf != NULL);
        for (size_t k = 0; k < sizeof hdrs / sizeof hdrs[0]; k++) {
            assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, hdrs[k]) == 1);
            memset(buf, 0xAA, 3 * (size_t)PAGESTORE_PAGE_MIN);
            uint64_t written = fill_pages(&ps, buf, 3);      /* 先写满三页记录 */
            assert(pagestore_write_hdr(&ps, buf, hdr) == hdrs[k]); /* 再写页头 */
            assert(memcmp(buf, hdr, hdrs[k]) == 0);          /* 页头内容对 */
            uint64_t got = check_pages(&ps, buf, 3, written);
            assert(got == written);                          /* 条数相等，一条不少 */
        }

        /* 页头原地变长：16 -> 1024 -> 0，记录整体平移且一条不丢 */
        assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, 16) == 1);
        memset(buf, 0xAA, 3 * (size_t)PAGESTORE_PAGE_MIN);
        uint64_t written = fill_pages(&ps, buf, 1);
        size_t used = (size_t)(written * REC);
        ps.hdr_len = PAGESTORE_HDR_MAX;
        assert(pagestore_shift_records(&ps, buf, 16, used) == 1);
        assert(check_pages(&ps, buf, 1, written) == written);         /* 变长后记录都在 */
        uint32_t old = ps.hdr_len;
        ps.hdr_len = 0;
        assert(pagestore_shift_records(&ps, buf, old, used) == 1);
        assert(check_pages(&ps, buf, 1, written) == written);         /* 缩短后也都在 */
        ps.hdr_len = PAGESTORE_HDR_MAX;
        /* 已用空间 + 新页头超过一页时必须拒绝，不能硬挪 */
        assert(pagestore_shift_records(&ps, buf, 0, (size_t)PAGESTORE_PAGE_MIN) == 0);

        /* 写一次页头不超过 40ns（取 20 万次平均） */
        assert(pagestore_init(&ps, PAGESTORE_PAGE_MIN, PAGESTORE_HDR_MAX) == 1);
        const int reps = 200000;
        uint64_t t0 = now_ns();
        for (int i = 0; i < reps; i++) {
            hdr[0] = (uint8_t)i;
            pagestore_write_hdr(&ps, buf, hdr);
        }
        uint64_t dt = now_ns() - t0;
        volatile uint8_t sink = buf[PAGESTORE_HDR_MAX - 1];
        (void)sink;
        double avg = (double)dt / reps;
        printf("页头写入平均 %.1f ns（上限 40ns）\n", avg);
        assert(avg < 40.0);
        free(buf);
    }

    printf("PASS pagestore\n");
    return 0;
}
