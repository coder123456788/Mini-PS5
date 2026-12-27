#ifndef MINI_PS5_ARENA_H
#define MINI_PS5_ARENA_H
#include <stddef.h>
/* Original caller-owned arena allocator for Mini PS5 homebrew.
 * No malloc, no OS calls: caller supplies backing buffer (static,
 * stack or platform memory). Bump allocation with alignment,
 * overflow checks, mark/rewind and usage stats. Individual frees
 * are intentionally unsupported; reset/rewind reclaims in bulk. */
typedef struct {
 unsigned char *base; size_t capacity, used, peak, alloc_count, failed_count;
} arena_t;
typedef struct { size_t used, alloc_count; } arena_mark_t;
void arena_init(arena_t *a, void *buffer, size_t capacity);
void *arena_alloc(arena_t *a, size_t size, size_t alignment);
void *arena_alloc_zero(arena_t *a, size_t count, size_t elem_size, size_t alignment);
char *arena_strdup(arena_t *a, const char *s);
arena_mark_t arena_mark(const arena_t *a);
int arena_rewind(arena_t *a, arena_mark_t mark);
void arena_reset(arena_t *a);
size_t arena_remaining(const arena_t *a);
#endif
