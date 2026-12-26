#ifndef MINI_PS5_HWINFO_H
#define MINI_PS5_HWINFO_H
#include <stddef.h>
#include "platform.h"
/* Hardware information reporting. Values are supplied by the caller;
   the documented PS5 Slim defaults below are published specifications,
   NOT measurements from a console. Reports must say so. */
typedef struct {
 const char *model;       /* e.g. "PS5 Slim (documented spec)" */
 const char *cpu;         /* e.g. "8c/16t Zen 2" */
 const char *gpu;         /* e.g. "RDNA 2, 36 CU" */
 int ram_mb;              /* unified memory, 0 = unknown */
 int storage_gb;          /* internal storage, 0 = unknown */
 firmware_version_t firmware;
 int measured;            /* 1 = measured on hardware, 0 = documented/assumed */
} hwinfo_t;
void hwinfo_ps5_slim_documented(hwinfo_t *info);
/* Format a plain-text report. Returns bytes written excl. NUL, -1 if too small. */
int hwinfo_format_report(const hwinfo_t *info, char *buf, size_t buf_size);
#endif
