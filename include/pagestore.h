#include <stdint.h>
#include <stddef.h>

/* 分页记录存储：第 1 页开头是 4 字节大端长度前缀 + 可变长页头，
 * 记录紧跟页头之后。页头只落在第 1 页内，最长 PAGESTORE_HDR_MAX 字节；
 * 页头变长时第 1 页的记录整体后移，一条不少。 */

#define PAGESTORE_HDR_MAX 1024u
#define PAGESTORE_HDR_LEN_SIZE 4u

typedef struct {
    uint8_t *pages;      /* n_pages * page_size 的连续页缓冲 */
    size_t   page_size;
    size_t   n_pages;
    uint32_t hdr_len;    /* 当前页头长度 */
    size_t  *used;       /* used[i]：第 i 页的记录字节数（不含页头） */
    size_t   cur;        /* 追加游标：当前页号 */
} pagestore_t;

void pagestore_init(pagestore_t *ps, uint8_t *pages, size_t page_size,
                    size_t n_pages, size_t *used);

/* 第 i 页记录区的起始偏移（第 1 页要跳过长度前缀和页头） */
size_t pagestore_data_start(const pagestore_t *ps, size_t page_idx);

/* 写页头：返回 1 成功；页头超长或第 1 页放不下时返回 0，存储保持原样 */
int pagestore_set_header(pagestore_t *ps, const uint8_t *hdr, uint32_t len);

/* 读页头：*hdr 指向存储内部，*len 为页头长度 */
void pagestore_header(const pagestore_t *ps, const uint8_t **hdr, uint32_t *len);

/* 追加一条记录，当前页放不下就进下一页；返回 1 成功，0 空间不足 */
int pagestore_append(pagestore_t *ps, const uint8_t *rec, uint32_t len);

typedef struct { size_t page, off; } pagestore_iter_t;

void pagestore_iter_begin(const pagestore_t *ps, pagestore_iter_t *it);

/* 按追加顺序取下一条记录，*rec 指向存储内部；返回 1 拿到，0 读完 */
int pagestore_iter_next(const pagestore_t *ps, pagestore_iter_t *it,
                        const uint8_t **rec, uint32_t *len);
