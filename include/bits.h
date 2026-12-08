#include <stdint.h>
#include <stddef.h>

/* 位读取器：从小端字节流里按位取，越界必须失败而不是读脏 */
typedef struct {
    const uint8_t *buf;
    size_t len;
    size_t pos; /* 已读位数 */
} bitreader_t;

void br_init(bitreader_t *r, const uint8_t *buf, size_t len);

/* 取 n 位（n<=32），返回 1 成功 */
int br_read(bitreader_t *r, int n, uint32_t *out);
