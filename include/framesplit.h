#include <stdint.h>
#include <stddef.h>

/* 按分隔符切帧：连续两个 0x00 是一帧结束，单 0x00 是转义 */
size_t split_frames(const uint8_t *in, size_t n, size_t *offsets, size_t *lens, size_t max);
