#ifndef MINI_PS5_HWINFO_H
#define MINI_PS5_HWINFO_H
#include <stddef.h>
#include "platform.h"
/* Hardware information reporting.
 *
 * Two deliberately separate kinds of data:
 *  - hwinfo_t: documented PS5 Slim specifications supplied by the
 *    caller. NOT measured from a console; reports must say so.
 *  - host_hwinfo_t: measured on the machine this program is running
 *    on (a Linux/Windows/macOS host PC, or a PS4 running Linux).
 *    It is never PS5 data and must never be presented as PS5
 *    detection: there is no legitimate off-console way to detect a
 *    PS5, so none is faked. Recognising a PS4 Linux host from its
 *    own measured CPU string (below) is host classification only. */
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

/* Measured host information. Strings are owned buffers, always
   NUL-terminated; "unknown" when a field cannot be measured.
   Counts/sizes are 0 when unknown. */
#define HOST_HWINFO_TEXT_MAX 128
typedef struct {
 char os_name[64];        /* e.g. "Ubuntu", "Windows", "Darwin" */
 char os_version[HOST_HWINFO_TEXT_MAX]; /* e.g. "24.04", kernel release */
 char arch[32];           /* e.g. "x86_64", "AMD64", "aarch64" */
 char cpu_model[HOST_HWINFO_TEXT_MAX];
 int cpu_logical;         /* logical processors online, 0 = unknown */
 long long ram_total_mb;  /* 0 = unknown */
 long long ram_available_mb; /* 0 = unknown (not all OSes report it) */
} host_hwinfo_t;

/* Classification of the measured host, from its measured strings.
   PS4_LINUX means the host CPU string names the PS4 APU family
   (AMD LVP2C-A0 as measured under PS4 Linux, or the Liverpool /
   Belize codenames). It is a statement about this host only,
   labelled host-measured wherever reported; it is not PS5
   detection and carries no PS5 specification data. GENERIC is any
   other identified CPU; UNKNOWN is NULL/empty/"unknown" input. */
typedef enum {
 HWINFO_HOST_UNKNOWN=0,
 HWINFO_HOST_GENERIC,
 HWINFO_HOST_PS4_LINUX
} hwinfo_host_class_t;
/* Pure classifier: no platform calls, portable C11, unit-testable
   with plain strings. Case-insensitive substring match. */
hwinfo_host_class_t hwinfo_classify_host_cpu(const char *cpu_model);
/* Classify a measured host report by its cpu_model field.
   NULL report => HWINFO_HOST_UNKNOWN. */
hwinfo_host_class_t hwinfo_classify_host(const host_hwinfo_t *info);
/* Stable label, e.g. "ps4-linux (host-measured)". Never NULL. */
const char *hwinfo_host_class_name(hwinfo_host_class_t cls);

/* Query the host this process runs on.
   Linux: /proc/cpuinfo, /proc/meminfo, /etc/os-release, uname(2).
   Windows: GetNativeSystemInfo, GlobalMemoryStatusEx,
            RtlGetVersion (via ntdll), PROCESSOR_IDENTIFIER.
   Other POSIX: uname(2) + sysconf() where available.
   Returns 0 if at least the OS/arch was identified, -1 on NULL or
   when nothing at all could be measured. Unknown fields stay
   "unknown"/0 rather than being guessed. */
int hwinfo_host_query(host_hwinfo_t *out);
/* Report explicitly labelled host-measured / not a PS5.
   Returns bytes written excl. NUL, -1 if too small/NULL. */
int hwinfo_host_format_report(const host_hwinfo_t *info, char *buf, size_t buf_size);

/* Pure text parsers (unit-testable without a real /proc or /etc).
   Each returns 0 if it extracted at least one requested field,
   -1 on NULL/empty input or when nothing matched. Output pointers
   may be NULL to skip a field. */
/* /proc/cpuinfo: first "model name" value; count of "processor" entries. */
int hwinfo_parse_cpuinfo(const char *text, char *model, size_t model_size,
                         int *logical);
/* /proc/meminfo: MemTotal / MemAvailable (kB in the file, MB out). */
int hwinfo_parse_meminfo(const char *text, long long *total_mb,
                         long long *available_mb);
/* /etc/os-release: NAME (fallback PRETTY_NAME) and VERSION_ID
   (fallback VERSION). Values may be quoted in the file. */
int hwinfo_parse_os_release(const char *text, char *name, size_t name_size,
                            char *version, size_t version_size);
#endif
