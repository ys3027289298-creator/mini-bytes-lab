#include <stdint.h>
#include <stddef.h>

/* 位读取器：从字节流里按位取，低位在前（LSB-first），越界必须失败而不是读脏 */
typedef struct {
    const uint8_t *buf;
    size_t len;
    size_t pos; /* 已读位数 */
} bitreader_t;

void br_init(bitreader_t *r, const uint8_t *buf, size_t len);

/* 取 n 位（1<=n<=64），值写入 *out，返回 1 成功，0 参数非法或越界 */
int br_read(bitreader_t *r, int n, uint64_t *out);

/* 窥视当前位置起 n 位但不推进游标，语义同 br_read */
int br_peek(const bitreader_t *r, int n, uint64_t *out);
