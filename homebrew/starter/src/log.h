#ifndef MINI_PS5_LOG_H
#define MINI_PS5_LOG_H
#include <stddef.h>
typedef enum { LOG_DEBUG=0, LOG_INFO, LOG_WARN, LOG_ERROR, LOG_OFF } log_level_t;
typedef void (*log_sink_fn)(log_level_t level, const char *message, void *user);
typedef struct { log_level_t min_level; log_sink_fn sink; void *user; } logger_t;
void logger_init(logger_t *log, log_level_t min_level, log_sink_fn sink, void *user);
const char *log_level_name(log_level_t level);
/* Returns 1 if emitted, 0 if filtered/invalid. Message is formatted into a fixed buffer. */
int logger_write(logger_t *log, log_level_t level, const char *fmt, ...);
void log_sink_stderr(log_level_t level, const char *message, void *user);
#endif
