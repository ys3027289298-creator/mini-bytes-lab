#include <stdint.h>
#include <stddef.h>

/* 分页记录存储布局：
 * - 每页固定 page_size 字节（4MiB..64MiB），页与页严格按 page_size 步进，互不重叠；
 * - 页头只放第 0 页开头，长度 0..1024 字节，绝不溢出到记录区或下一页；
 * - 第 0 页的记录区紧跟页头，页头变长记录整体后挪；
 * - 其余页从页首开始放记录，记录定长、页内顺排、不跨页。
 */

#define PAGESTORE_HDR_MAX  1024u
#define PAGESTORE_PAGE_MIN (4ull << 20)
#define PAGESTORE_PAGE_MAX (64ull << 20)

typedef struct {
    uint64_t page_size; /* 页大小，4MiB..64MiB */
    uint32_t hdr_len;   /* 页头长度，0..1024，只占第 0 页 */
} pagestore_t;

/* 参数非法返回 0 */
int pagestore_init(pagestore_t *ps, uint64_t page_size, uint32_t hdr_len);

/* 第 0 页 / 普通页各能放下多少条 rec_len 字节的记录；rec_len 为 0 或一页放不下返回 0 */
uint64_t pagestore_capacity(const pagestore_t *ps, uint32_t rec_len);
uint64_t pagestore_capacity_full(const pagestore_t *ps, uint32_t rec_len);

/* 第 page_no 页第 rec_idx 条记录的字节偏移，放不进本页返回 0 */
int pagestore_off(const pagestore_t *ps, uint64_t page_no, uint64_t rec_idx,
                  uint32_t rec_len, uint64_t *off);

/* 写页头：只写第 0 页前 hdr_len 字节，返回写入字节数 */
size_t pagestore_write_hdr(const pagestore_t *ps, uint8_t *page0, const uint8_t *hdr);

/* 页头长度从 old_hdr_len 变为 ps->hdr_len：把第 0 页已用的记录区整体平移，
 * used 是记录区已用字节数；新页头下放不下返回 0，记录一条不丢 */
int pagestore_shift_records(const pagestore_t *ps, uint8_t *page0,
                            uint32_t old_hdr_len, size_t used);
