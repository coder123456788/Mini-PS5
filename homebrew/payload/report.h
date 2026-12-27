#ifndef MINI_PS5_PAYLOAD_REPORT_H
#define MINI_PS5_PAYLOAD_REPORT_H

#include <stddef.h>

/* Format the one-line status message shown by the payload.
 * model may be NULL/empty (reported as "unknown model").
 * cpu_temp_c < 0 means unavailable and is omitted.
 * Returns the number of characters written, excluding the NUL,
 * or -1 if out is NULL or out_size is too small. */
int mini_ps5_format_report(char *out, size_t out_size,
                           const char *model, int cpu_temp_c);

#endif
