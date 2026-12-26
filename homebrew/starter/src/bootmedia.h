#ifndef MINI_PS5_BOOTMEDIA_H
#define MINI_PS5_BOOTMEDIA_H
#include <stddef.h>
/* Boot-media layout checker for the PS5 Linux USB boot partition.
 *
 * Pure logic only: the caller supplies an in-memory listing (names,
 * sizes, and optionally the text contents of the two small text
 * files). This module makes no filesystem or platform calls, so it
 * behaves identically on Linux, Windows and macOS and is unit
 * testable without a real drive. A future platform layer enumerates
 * the FAT32 partition and feeds the result in here.
 *
 * Layout verified in docs/BOOT-MEDIA.md and docs/BOOT-CHAIN.md:
 * the FAT32 boot partition (label "boot", 500 MiB by default) holds
 * exactly the files the loader reads: the kernel image "bzImage",
 * the initial ramdisk "initrd.img", "cmdline.txt" (kernel command
 * line, including root=LABEL=<distro>) and "vram.txt" (VRAM size,
 * default 0x20000000 = 512 MB). The loader has built-in defaults if
 * cmdline.txt / vram.txt are absent, so by default a missing text
 * file is a warning, not an error; set require_text_files for a
 * strict exactly-four-files check. Extra files are a warning only
 * (multi-distro images legitimately carry more, e.g. kexec scripts).
 *
 * This checks layout sanity only. It says nothing about whether a
 * given firmware can boot Linux: support currently ends at 13.60
 * and 14.40 is blocked (see docs/BOOT-CHAIN.md). */

#define BOOTMEDIA_KERNEL_NAME "bzImage"
#define BOOTMEDIA_INITRD_NAME "initrd.img"
#define BOOTMEDIA_CMDLINE_NAME "cmdline.txt"
#define BOOTMEDIA_VRAM_NAME "vram.txt"

/* Documented defaults (docs/BOOT-MEDIA.md). */
#define BOOTMEDIA_DEFAULT_VRAM_BYTES 0x20000000ULL /* 512 MB */
#define BOOTMEDIA_DEFAULT_PARTITION_BYTES (500ULL * 1024ULL * 1024ULL)

/* Sanity bounds, not loader requirements: they exist to catch empty,
 * truncated or wrong files before a boot attempt. */
#define BOOTMEDIA_KERNEL_MIN_BYTES (64ULL * 1024ULL)
#define BOOTMEDIA_INITRD_MIN_BYTES (4ULL * 1024ULL)
#define BOOTMEDIA_TEXT_MAX_BYTES (64ULL * 1024ULL)
#define BOOTMEDIA_FAT32_MAX_FILE_BYTES 0xFFFFFFFFULL /* FAT32 limit */
#define BOOTMEDIA_VRAM_MAX_BYTES (8ULL * 1024ULL * 1024ULL * 1024ULL)
#define BOOTMEDIA_CMDLINE_MAX_CHARS 2047
#define BOOTMEDIA_ROOT_LABEL_MAX 64

/* One file in the listing. name may be a bare name or a path with
 * '/' or '\\' separators (only the final component is matched, so a
 * listing taken on any OS works). Matching is case-insensitive
 * (FAT32), but a name that differs in case from the documented one
 * is flagged. text is the file contents for cmdline.txt/vram.txt,
 * or NULL when the caller only has a listing; content checks are
 * then skipped and flagged as unchecked. Ignored for other files. */
typedef struct {
 const char *name;
 unsigned long long size;
 const char *text;
} bootmedia_entry_t;

typedef struct {
 unsigned long long boot_partition_bytes; /* 0 = documented 500 MiB */
 int require_text_files; /* 1: missing cmdline/vram is an error */
} bootmedia_options_t;

/* Issue bits. Bits in BOOTMEDIA_WARNING_MASK are warnings; every
 * other bit is an error that makes the layout not bootable as-is. */
enum {
 BOOTMEDIA_ISSUE_MISSING_KERNEL  = 1u << 0,
 BOOTMEDIA_ISSUE_MISSING_INITRD  = 1u << 1,
 BOOTMEDIA_ISSUE_MISSING_CMDLINE = 1u << 2, /* warning unless strict */
 BOOTMEDIA_ISSUE_MISSING_VRAM    = 1u << 3, /* warning unless strict */
 BOOTMEDIA_ISSUE_EMPTY_FILE      = 1u << 4,
 BOOTMEDIA_ISSUE_FILE_TOO_SMALL  = 1u << 5,
 BOOTMEDIA_ISSUE_FILE_TOO_LARGE  = 1u << 6,
 BOOTMEDIA_ISSUE_TOTAL_TOO_LARGE = 1u << 7,
 BOOTMEDIA_ISSUE_DUPLICATE_FILE  = 1u << 8,
 BOOTMEDIA_ISSUE_UNKNOWN_FILE    = 1u << 9,  /* warning */
 BOOTMEDIA_ISSUE_NAME_CASE       = 1u << 10, /* warning */
 BOOTMEDIA_ISSUE_BAD_ENTRY       = 1u << 11,
 BOOTMEDIA_ISSUE_CONTENT_UNCHECKED = 1u << 12, /* warning */
 BOOTMEDIA_ISSUE_BAD_CMDLINE     = 1u << 13,
 BOOTMEDIA_ISSUE_CMDLINE_NO_ROOT = 1u << 14,
 BOOTMEDIA_ISSUE_BAD_VRAM        = 1u << 15,
 BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE = 1u << 16
};
#define BOOTMEDIA_WARNING_MASK \
 (BOOTMEDIA_ISSUE_MISSING_CMDLINE | BOOTMEDIA_ISSUE_MISSING_VRAM | \
  BOOTMEDIA_ISSUE_UNKNOWN_FILE | BOOTMEDIA_ISSUE_NAME_CASE | \
  BOOTMEDIA_ISSUE_CONTENT_UNCHECKED)

typedef struct {
 unsigned issues;       /* bitmask of BOOTMEDIA_ISSUE_* */
 int error_count;       /* number of error bits set */
 int warning_count;     /* number of warning bits set */
 int has_kernel, has_initrd, has_cmdline, has_vram;
 unsigned long long kernel_bytes, initrd_bytes;
 unsigned long long cmdline_bytes, vram_file_bytes;
 unsigned long long total_bytes; /* all listed files */
 /* Parsed VRAM size; the documented default when vram.txt is
    absent (vram_is_default=1), 0 when present but unparsable. */
 unsigned long long vram_bytes;
 int vram_is_default;
 /* Label from root=LABEL=<label> in cmdline.txt, "" if the root=
    value is not a LABEL= form or cmdline was not supplied. */
 char root_label[BOOTMEDIA_ROOT_LABEL_MAX];
 int cmdline_tokens;    /* tokens parsed, 0 if not supplied */
} bootmedia_report_t;

/* Validate a boot-partition listing. options may be NULL (documented
 * defaults). Fills *report when non-NULL. Returns 0 when there are
 * no errors (warnings allowed), 1 when errors were found, -1 on
 * invalid arguments (NULL entries with count > 0). */
int bootmedia_check(const bootmedia_entry_t *entries, size_t count,
                    const bootmedia_options_t *options,
                    bootmedia_report_t *report);

/* Parse vram.txt contents: a single unsigned number, decimal or
 * 0x-prefixed hex, with optional surrounding whitespace/newline.
 * Returns 0 and stores the value, or -1 on NULL/empty/trailing
 * garbage/overflow. Range checking is bootmedia_check's job. */
int bootmedia_parse_vram(const char *text, unsigned long long *out);

/* Parse cmdline.txt contents: whitespace-separated tokens. Extracts
 * the label from a root=LABEL=<label> token (last root= wins, as in
 * the kernel) into root_label when non-NULL, and the token count
 * into token_count when non-NULL. Returns 0 when a root= token was
 * found, 1 when the line is well-formed but has no root=, -1 when
 * NULL/empty/over-long or containing control characters. */
int bootmedia_parse_cmdline(const char *text, char *root_label,
                            size_t root_label_size, int *token_count);

/* Stable short name for one issue bit, e.g. "missing-kernel".
 * Never NULL; unknown bits return "unknown". */
const char *bootmedia_issue_name(unsigned issue_bit);

/* One-line summary, e.g.
 * "bootmedia: ok (kernel 123 bytes, initrd 456 bytes, vram 512 MB
 * default, root=LABEL=ubuntu2604, 0 errors, 1 warnings)".
 * Returns bytes written excl. NUL, -1 if too small/NULL. */
int bootmedia_format_report(const bootmedia_report_t *report,
                            char *buf, size_t buf_size);
#endif
