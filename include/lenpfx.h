#include <stdint.h>
#include <stddef.h>

/* 长度前缀帧：先读 4 字节大端长度，再读内容，不够就等下一批 */
typedef struct {
    uint32_t want;   /* 需要的总字节数，0 表示还没读到头 */
    uint32_t have;   /* 已经吃进去的字节数 */
    uint8_t  head[4];
    int      got_head;
} frame_t;

void frame_reset(frame_t *f);

/* 返回 1 拿到整帧（*body/*blen 指向 buf 内部），0 还需更多数据，-1 长度非法 */
int frame_feed(frame_t *f, const uint8_t *buf, size_t len, size_t *consumed,
               const uint8_t **body, size_t *blen);
