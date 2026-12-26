#ifndef MINI_PS5_HWCOMPAT_H
#define MINI_PS5_HWCOMPAT_H
#include <stddef.h>
#include "hwinfo.h"
/* Hardware compatibility checker: compare a supplied key:value
 * hardware report against the documented PS5 Slim specification.
 *
 * Two kinds of data are compared, and they must never be conflated:
 *  - the report text, which is either host-measured (measured on
 *    the PC / PS4-Linux host that produced it) or unverified text
 *    from a file. It is never PS5 data.
 *  - the documented PS5 Slim spec constants below, which are
 *    documented-not-measured (see hwinfo_ps5_slim_documented and
 *    docs/HARDWARE.md).
 * A field matching the documented spec does NOT mean the report
 * came from a PS5, and a mismatch does NOT mean the host is faulty:
 * this only flags where a rehearsal host differs from the
 * documented console spec, so expectations can be calibrated.
 * There is no PS5 detection here, and none is claimed.
 *
 * Accepted report lines are "key: value" (the format emitted by
 * hwinfo_host_format_report / hwinfo_format_report) or
 * "key=value". Recognised keys, with the documented-spec field
 * each is compared against:
 *   host_arch / arch                  -> x86_64
 *   host_cpu / cpu                    -> documented CPU string
 *   host_cpu_logical / cpu_logical /
 *     cpu_threads                     -> 16 (8c/16t)
 *   cpu_cores / host_cpu_cores        -> 8
 *   host_ram_total_mb / ram_mb        -> 16384 MB (tolerance below)
 *   storage_gb                        -> 1000 GB (tolerance below)
 *   gpu                               -> documented GPU string
 *   firmware                          -> 14.40 (preserved target)
 *   source                            -> carried through, not compared
 * Blank lines and '#' comments are ignored; unknown keys are
 * counted and ignored; lines without a separator are malformed.
 * "unknown" values count as not measured, not as mismatches. */

/* Documented PS5 Slim spec constants (docs/HARDWARE.md,
 * hwinfo_ps5_slim_documented). Documented-not-measured. */
#define HWCOMPAT_PS5_ARCH "x86_64"
#define HWCOMPAT_PS5_CPU_CORES 8
#define HWCOMPAT_PS5_CPU_THREADS 16
#define HWCOMPAT_PS5_RAM_MB 16384LL
#define HWCOMPAT_PS5_STORAGE_GB 1000LL
#define HWCOMPAT_PS5_GPU_CU 36
#define HWCOMPAT_PS5_FIRMWARE_MAJOR 14
#define HWCOMPAT_PS5_FIRMWARE_MINOR 40
/* Measured/usable figures differ from headline spec (firmware
 * reserves memory; drives report GiB), so numeric memory/storage
 * fields match within a band instead of exactly. The band is
 * reported, never hidden. */
#define HWCOMPAT_RAM_TOLERANCE_MB 1024LL
#define HWCOMPAT_STORAGE_TOLERANCE_GB 100LL

/* Presence bits for parsed fields. */
enum {
 HWCOMPAT_HAS_ARCH       = 1u << 0,
 HWCOMPAT_HAS_CPU        = 1u << 1,
 HWCOMPAT_HAS_CPU_CORES  = 1u << 2,
 HWCOMPAT_HAS_CPU_THREADS= 1u << 3,
 HWCOMPAT_HAS_RAM        = 1u << 4,
 HWCOMPAT_HAS_STORAGE    = 1u << 5,
 HWCOMPAT_HAS_GPU        = 1u << 6,
 HWCOMPAT_HAS_FIRMWARE   = 1u << 7,
 HWCOMPAT_HAS_SOURCE     = 1u << 8
};

typedef struct {
 char arch[32];
 char cpu[HOST_HWINFO_TEXT_MAX];
 char gpu[HOST_HWINFO_TEXT_MAX];
 char firmware[32];
 char source[HOST_HWINFO_TEXT_MAX];
 long long cpu_cores;   /* valid only with HWCOMPAT_HAS_CPU_CORES */
 long long cpu_threads; /* valid only with HWCOMPAT_HAS_CPU_THREADS */
 long long ram_mb;      /* valid only with HWCOMPAT_HAS_RAM */
 long long storage_gb;  /* valid only with HWCOMPAT_HAS_STORAGE */
 unsigned present;      /* HWCOMPAT_HAS_* bitmask */
 int unknown_keys;      /* recognised format, unrecognised key */
 int malformed_lines;   /* no key/value separator */
} hwcompat_report_t;

/* Parse report text into *out (zeroed first). Last value wins for
 * repeated keys, as in config parsing. Returns 0 when at least one
 * recognised field was parsed, -1 on NULL/empty input or when no
 * recognised field was present. Malformed lines do not fail the
 * parse; they are counted in out->malformed_lines. */
int hwcompat_parse_report(const char *text, hwcompat_report_t *out);

typedef enum {
 HWCOMPAT_FIELD_UNKNOWN=0, /* absent or "unknown": not measured */
 HWCOMPAT_FIELD_MATCH,     /* equals documented spec (within band) */
 HWCOMPAT_FIELD_MISMATCH   /* differs from documented spec */
} hwcompat_field_status_t;

typedef struct {
 hwcompat_field_status_t arch, cpu, cpu_cores, cpu_threads;
 hwcompat_field_status_t ram, storage, gpu, firmware;
 int match_count, mismatch_count, unknown_count;
} hwcompat_result_t;

/* Compare a parsed report against the documented spec constants.
 * Pure logic, no platform calls. Returns 0 when there are no
 * mismatches (unknowns allowed), 1 when mismatches were found,
 * -1 on NULL arguments. With strict != 0, unknown fields also
 * count as a failure for the return value (counts are unchanged). */
int hwcompat_compare(const hwcompat_report_t *report, int strict,
                     hwcompat_result_t *result);

/* Stable label: "match", "MISMATCH" or "unknown". Never NULL. */
const char *hwcompat_field_status_name(hwcompat_field_status_t status);

/* Multi-line report: header restating the host-measured vs
 * documented-not-measured distinction, one line per field
 * ("ram_mb: report=8192 documented=16384 (+/-1024) MISMATCH"),
 * summary counts, and a footer stating that matching is not PS5
 * detection. Returns bytes written excl. NUL, -1 if too small/NULL. */
int hwcompat_format_result(const hwcompat_report_t *report,
                           const hwcompat_result_t *result,
                           char *buf, size_t buf_size);
#endif
