#ifndef PS5_RESEARCH_APP_H
#define PS5_RESEARCH_APP_H

#include <stddef.h>

/* Pure logic, no platform calls: testable anywhere, portable to a
   future console SDK later by swapping the platform layer only. */

typedef struct {
    const char *platform_name; /* e.g. "linux", "windows", "unknown" */
    int firmware_major;        /* -1 if unknown */
    int firmware_minor;        /* -1 if unknown */
} app_info_t;

/* Fill info with build-time platform defaults. */
void app_info_init(app_info_t *info);

/* Write a greeting into buf (NUL-terminated). Returns bytes written
   excluding NUL, or -1 if buf too small / NULL. */
int app_greeting(const app_info_t *info, char *buf, size_t buf_size);

/* 1 if firmware is exactly 14.40 (the preserved research target),
   0 otherwise (including unknown). */
int app_is_target_firmware(const app_info_t *info);

#endif
