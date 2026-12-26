#ifndef MINI_PS5_LOG_H
#define MINI_PS5_LOG_H
#include <stddef.h>
#include <stdio.h>
typedef enum { LOG_DEBUG=0, LOG_INFO, LOG_WARN, LOG_ERROR, LOG_OFF } log_level_t;
typedef void (*log_sink_fn)(log_level_t level, const char *message, void *user);
typedef struct { log_level_t min_level; log_sink_fn sink; void *user; } logger_t;
void logger_init(logger_t *log, log_level_t min_level, log_sink_fn sink, void *user);
const char *log_level_name(log_level_t level);
/* Returns 1 if emitted, 0 if filtered/invalid. Message is formatted into a fixed buffer. */
int logger_write(logger_t *log, log_level_t level, const char *fmt, ...);
void log_sink_stderr(log_level_t level, const char *message, void *user);

/* File sink with size-based rotation, for future boot logs.
   Portable stdio only (Linux/Windows/macOS): appends "[LEVEL] msg"
   lines, flushing after each write so a crash keeps the log.
   When appending a line would exceed max_bytes (and the file is
   non-empty), the file rotates first: path -> path.1, path.1 ->
   path.2, ... keeping `backups` old files; the oldest is deleted.
   max_bytes <= 0 disables rotation. backups is clamped to 0..9;
   backups == 0 means rotation truncates instead of keeping a copy.
   A single line longer than max_bytes is still written whole. */
#define LOG_FILE_PATH_MAX 512
#define LOG_FILE_MAX_BACKUPS 9
typedef struct {
 FILE *fp;
 char path[LOG_FILE_PATH_MAX];
 long max_bytes;
 long bytes_written; /* current size of path, incl. pre-existing content */
 int backups;
} log_file_sink_t;
/* Open (append) path. Returns 0 ok, -1 on NULL/empty/too-long path
   or when the file cannot be opened. On failure the sink is left
   closed and safe to pass to log_file_sink_close(). */
int log_file_sink_open(log_file_sink_t *sink, const char *path,
                       long max_bytes, int backups);
void log_file_sink_close(log_file_sink_t *sink);
/* log_sink_fn-compatible: user must point at an open log_file_sink_t. */
void log_sink_file(log_level_t level, const char *message, void *user);
#endif
