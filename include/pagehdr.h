#include <stdint.h>
#include <stddef.h>

/* 页头：magic(2) + 版本(1) + 类型(1) + 负载长度(4)，共 8 字节 */
typedef struct {
    uint16_t magic;
    uint8_t  version;
    uint8_t  kind;
    uint32_t payload;
} pagehdr_t;

int pagehdr_parse(const uint8_t *buf, size_t len, pagehdr_t *out);
size_t pagehdr_write(const pagehdr_t *h, uint8_t *buf, size_t cap);
int pagehdr_valid(const pagehdr_t *h, size_t frame_len);
