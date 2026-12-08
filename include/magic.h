#include <stdint.h>
#include <stddef.h>

/* 文件头魔数识别：够长才看得见，短了就是"无法判断" */
typedef enum { FMT_UNKNOWN = 0, FMT_PNG, FMT_GZIP, FMT_ZIP, FMT_SHORT } fmt_t;

fmt_t magic_probe(const uint8_t *buf, size_t len);

const char *magic_name(fmt_t f);
