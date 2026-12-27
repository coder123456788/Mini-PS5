#ifndef MINI_PS5_DIAG_H
#define MINI_PS5_DIAG_H
#include <stddef.h>
#include <stdint.h>
/* Original fixed-size diagnostics ring log for Mini PS5 homebrew.
 * Caller-owned storage, no allocation or I/O. Entries carry a
 * monotonic sequence, level, numeric code, value and short message;
 * oldest entries are overwritten and counted as dropped. Designed
 * for payload/framework diagnostics that must not allocate. */
#define DIAG_MSG_MAX 48
enum { DIAG_DEBUG=0, DIAG_INFO=1, DIAG_WARN=2, DIAG_ERROR=3 };
typedef struct {
 uint32_t seq; uint8_t level; int32_t code; int64_t value;
 char msg[DIAG_MSG_MAX];
} diag_entry_t;
typedef struct {
 diag_entry_t *entries; size_t capacity, head, count;
 uint32_t next_seq; uint64_t dropped;
} diag_t;
void diag_init(diag_t *d, diag_entry_t *storage, size_t capacity);
int diag_push(diag_t *d, int level, int32_t code, int64_t value, const char *msg);
const diag_entry_t *diag_get(const diag_t *d, size_t index_oldest_first);
int diag_format(const diag_t *d, char *buf, size_t n);
const char *diag_level_name(int level);
#endif
