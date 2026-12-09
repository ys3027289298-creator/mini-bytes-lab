#define _POSIX_C_SOURCE 199309L /* clock_gettime */

#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "pagestore.h"

/* 第 i 条记录的第 j 个字节，确定性生成，便于逐字节核对 */
static uint8_t rec_byte(size_t i, size_t j) {
    return (uint8_t)(i * 31 + j * 7 + 13);
}

static size_t rec_len(size_t i) {
    return 16 + (i * 37) % 64; /* 16..79 字节 */
}

static void fill_rec(uint8_t *buf, size_t i, size_t len) {
    for (size_t j = 0; j < len; j++) buf[j] = rec_byte(i, j);
}

/* 核对读到的第 i 条记录内容 */
static void check_rec(const uint8_t *rec, uint32_t len, size_t i) {
    assert(len == rec_len(i));
    for (size_t j = 0; j < len; j++) assert(rec[j] == rec_byte(i, j));
}

/* 页头第 j 个字节 */
static uint8_t hdr_byte(size_t j) {
    return (uint8_t)(j * 3 + 0xA5);
}

/* 遍历全部记录，条数和内容必须和写入的一致（验收 3、4） */
static void check_all_records(const pagestore_t *ps, size_t expect) {
    pagestore_iter_t it;
    const uint8_t *rec;
    uint32_t len;
    size_t n = 0;
    for (pagestore_iter_begin(ps, &it);
         pagestore_iter_next(ps, &it, &rec, &len); n++)
        check_rec(rec, len, n);
    assert(n == expect);
}

/* 核对页头还在第 1 页内且内容正确（验收 1） */
static void check_header(const pagestore_t *ps, uint32_t hdr_len) {
    const uint8_t *hdr;
    uint32_t len;
    pagestore_header(ps, &hdr, &len);
    assert(len == hdr_len);
    for (size_t j = 0; j < len; j++) assert(hdr[j] == hdr_byte(j));
    /* 页头 + 第 1 页记录不能越过第 1 页 */
    assert(pagestore_data_start(ps, 0) + ps->used[0] <= ps->page_size);
}

static pagestore_t *make_store(size_t page_size, size_t n_pages, size_t **used_out) {
    uint8_t *pages = malloc(page_size * n_pages);
    size_t *used = malloc(n_pages * sizeof(size_t));
    pagestore_t *ps = malloc(sizeof(pagestore_t));
    assert(pages && used && ps);
    memset(pages, 0, page_size * n_pages);
    pagestore_init(ps, pages, page_size, n_pages, used);
    *used_out = used;
    return ps;
}

static void free_store(pagestore_t *ps, size_t *used) {
    free(ps->pages);
    free(used);
    free(ps);
}

/* 验收 1、2、3：页头从 16 涨到 512，第 1 页记录整体后移、一条不少，
 * 第 2 页的字节一个都不许被动到（复现原 bug 场景） */
static void test_grow_shifts_records(void) {
    size_t *used;
    pagestore_t *ps = make_store(8192, 4, &used);
    uint8_t buf[80];

    size_t n_rec = 100; /* 约 5KB 记录，都在第 1 页，给页头留足空位 */
    for (size_t i = 0; i < n_rec; i++) {
        fill_rec(buf, i, rec_len(i));
        assert(pagestore_append(ps, buf, (uint32_t)rec_len(i)));
    }

    /* 记下第 2 页开头 64 字节，页头怎么变都不许动它 */
    uint8_t page2_head[64];
    memcpy(page2_head, ps->pages + ps->page_size, 64);

    uint8_t hdr[PAGESTORE_HDR_MAX];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);

    assert(pagestore_set_header(ps, hdr, 16));
    assert(pagestore_data_start(ps, 0) == 4 + 16);
    check_header(ps, 16);
    check_all_records(ps, n_rec);

    assert(pagestore_set_header(ps, hdr, 512)); /* 超过 16，原 bug 在这里丢记录 */
    assert(pagestore_data_start(ps, 0) == 4 + 512);
    check_header(ps, 512);
    check_all_records(ps, n_rec);
    assert(!memcmp(ps->pages + ps->page_size, page2_head, 64));

    /* 缩短页头，记录往前挪回来 */
    assert(pagestore_set_header(ps, hdr, 8));
    assert(pagestore_data_start(ps, 0) == 4 + 8);
    check_all_records(ps, n_rec);
    assert(!memcmp(ps->pages + ps->page_size, page2_head, 64));

    free_store(ps, used);
    printf("PASS pagestore grow_shifts_records\n");
}

/* 验收 7：页头长度从 0 到 1024 每一档，前四条都满足 */
static void test_header_len_sweep(void) {
    size_t *used;
    pagestore_t *ps = make_store(1 << 20, 2, &used);
    uint8_t buf[80];

    size_t n_rec = 200;
    for (size_t i = 0; i < n_rec; i++) {
        fill_rec(buf, i, rec_len(i));
        assert(pagestore_append(ps, buf, (uint32_t)rec_len(i)));
    }

    uint8_t hdr[PAGESTORE_HDR_MAX];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);

    for (uint32_t len = 0; len <= PAGESTORE_HDR_MAX; len++) {
        assert(pagestore_set_header(ps, hdr, len));
        assert(pagestore_data_start(ps, 0) == 4 + len);
        check_header(ps, len);
        check_all_records(ps, n_rec);
    }
    for (uint32_t len = PAGESTORE_HDR_MAX; len-- > 0; ) { /* 再逐档缩回 0 */
        assert(pagestore_set_header(ps, hdr, len));
        check_header(ps, len);
        check_all_records(ps, n_rec);
    }

    /* 超长页头必须被拒，且存储原样不动 */
    assert(!pagestore_set_header(ps, hdr, PAGESTORE_HDR_MAX + 1));
    check_header(ps, 0);
    check_all_records(ps, n_rec);

    free_store(ps, used);
    printf("PASS pagestore header_len_sweep\n");
}

/* 验收 8：页大小 4MB 到 64MB 每一档，前三条都满足 */
static void test_page_size_sweep(void) {
    const size_t sizes[] = { 4u << 20, 8u << 20, 16u << 20, 32u << 20, 64u << 20 };
    uint8_t buf[80];
    uint8_t hdr[PAGESTORE_HDR_MAX];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);

    for (size_t s = 0; s < sizeof sizes / sizeof sizes[0]; s++) {
        size_t *used;
        pagestore_t *ps = make_store(sizes[s], 2, &used);

        size_t n_rec = 5000; /* 约 240KB 记录，在第 1 页 */
        for (size_t i = 0; i < n_rec; i++) {
            fill_rec(buf, i, rec_len(i));
            assert(pagestore_append(ps, buf, (uint32_t)rec_len(i)));
        }

        for (uint32_t len = 0; len <= PAGESTORE_HDR_MAX; len++) {
            assert(pagestore_set_header(ps, hdr, len));
            check_header(ps, len);
        }
        check_all_records(ps, n_rec);

        free_store(ps, used);
    }
    printf("PASS pagestore page_size_sweep\n");
}

/* 验收 6：一百万页，每页的第一条记录都读得出来 */
static void test_million_pages(void) {
    const size_t n_pages = 1000 * 1000;
    const size_t page_size = 256;
    size_t *used;
    pagestore_t *ps = make_store(page_size, n_pages, &used);

    /* 先放 40 字节页头：第 1 页剩余 212 字节，仍放得下一整条记录 */
    uint8_t hdr[40];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);
    assert(pagestore_set_header(ps, hdr, sizeof hdr));

    /* 每页只放得下一整条 200 字节记录，一百万条正好铺满一百万页 */
    uint8_t rec[200];
    for (size_t i = 0; i < n_pages; i++) {
        memset(rec, (int)(i & 0xff), sizeof rec);
        memcpy(rec, &i, sizeof i); /* 记录里带上页号，核对用 */
        assert(pagestore_append(ps, rec, sizeof rec));
    }
    assert(ps->cur == n_pages - 1);

    pagestore_iter_t it;
    const uint8_t *r;
    uint32_t len;
    size_t n = 0;
    for (pagestore_iter_begin(ps, &it);
         pagestore_iter_next(ps, &it, &r, &len); n++) {
        size_t idx;
        assert(len == sizeof rec);
        memcpy(&idx, r, sizeof idx);
        assert(idx == n); /* 第 n 页的第一条记录就是第 n 条，一条不丢 */
    }
    assert(n == n_pages);

    free_store(ps, used);
    printf("PASS pagestore million_pages\n");
}

/* 边界：第 1 页快满时页头放不下就必须整体拒绝，记录一条不动 */
static void test_header_no_room(void) {
    size_t *used;
    pagestore_t *ps = make_store(4096, 2, &used);
    uint8_t buf[80];

    size_t n_rec = 0;
    while (pagestore_append(ps, (fill_rec(buf, n_rec, rec_len(n_rec)), buf),
                            (uint32_t)rec_len(n_rec)))
        n_rec++;
    assert(ps->cur >= 1); /* 第 1 页已满，记录溢到后面的页 */

    uint8_t hdr[PAGESTORE_HDR_MAX];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);
    assert(!pagestore_set_header(ps, hdr, PAGESTORE_HDR_MAX)); /* 放不下，拒 */
    check_header(ps, 0);
    check_all_records(ps, n_rec);

    /* 比记录大的帧直接拒 */
    assert(!pagestore_append(ps, buf, 4096));

    free_store(ps, used);
    printf("PASS pagestore header_no_room\n");
}

/* 验收 5：写一次页头不超过 40 纳秒。
 * 按批计时（一批连续写再除批大小），避免把计时本身的开销算进去；
 * 每批在两个相邻长度之间来回切，保证每次写都真的搬数据。 */
static void test_header_write_speed(void) {
    size_t *used;
    pagestore_t *ps = make_store(4u << 20, 1, &used);

    uint8_t hdr[PAGESTORE_HDR_MAX];
    for (size_t j = 0; j < sizeof hdr; j++) hdr[j] = hdr_byte(j);

    const int batch = 100000;
    const uint32_t lens[][2] = { {0, 1}, {15, 16}, {511, 512}, {1023, 1024} };
    for (int r = 0; r < batch; r++) /* 先热身，避开冷缓存和调频爬坡 */
        assert(pagestore_set_header(ps, hdr, (uint32_t)(r & 1)));
    for (size_t k = 0; k < sizeof lens / sizeof lens[0]; k++) {
        double best = 0;
        for (int rep = 0; rep < 5; rep++) { /* 取最好的一批，排除调度抖动 */
            struct timespec t0, t1;
            clock_gettime(CLOCK_MONOTONIC, &t0);
            for (int r = 0; r < batch; r++)
                assert(pagestore_set_header(ps, hdr, lens[k][r & 1]));
            clock_gettime(CLOCK_MONOTONIC, &t1);
            double ns = (double)((t1.tv_sec - t0.tv_sec) * 1000000000ll
                               + (t1.tv_nsec - t0.tv_nsec)) / batch;
            if (rep == 0 || ns < best) best = ns;
        }
        printf("  header write %4u/%4u B: %.1f ns/op\n", lens[k][0], lens[k][1], best);
        assert(best < 40);
    }
    printf("PASS pagestore header_write_speed\n");

    free_store(ps, used);
}

int main(void) {
    test_grow_shifts_records();
    test_header_len_sweep();
    test_page_size_sweep();
    test_million_pages();
    test_header_no_room();
    test_header_write_speed();
    printf("PASS pagestore\n");
    return 0;
}
