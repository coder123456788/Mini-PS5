#ifndef MINI_PS5_ELFCHECK_H
#define MINI_PS5_ELFCHECK_H
#include <stddef.h>
#include <stdint.h>
/* Original offline ELF64 validator for Mini PS5 payload diagnostics.
 * Pure in-memory parsing: no file I/O, no execution, no loader calls.
 * Checks structure a payload loader depends on (header, program
 * headers, PT_LOAD bounds/alignment, entry point) and reports
 * reproducibility-relevant notes (build-id presence). It does NOT
 * prove a payload runs on any console or firmware. */
enum {
 ELFCHECK_ISSUE_TOO_SMALL=1u<<0, ELFCHECK_ISSUE_BAD_MAGIC=1u<<1,
 ELFCHECK_ISSUE_NOT_64=1u<<2, ELFCHECK_ISSUE_NOT_LE=1u<<3,
 ELFCHECK_ISSUE_BAD_VERSION=1u<<4, ELFCHECK_ISSUE_BAD_MACHINE=1u<<5,
 ELFCHECK_ISSUE_BAD_TYPE=1u<<6, ELFCHECK_ISSUE_BAD_PHDR=1u<<7,
 ELFCHECK_ISSUE_SEGMENT_OOB=1u<<8, ELFCHECK_ISSUE_BAD_ALIGN=1u<<9,
 ELFCHECK_ISSUE_ENTRY_OUTSIDE=1u<<10, ELFCHECK_ISSUE_NO_LOAD=1u<<11,
 ELFCHECK_ISSUE_OVERLAP=1u<<12, ELFCHECK_ISSUE_BUILD_ID=1u<<13,
 ELFCHECK_ISSUE_WX_SEGMENT=1u<<14
};
#define ELFCHECK_WARNING_MASK (ELFCHECK_ISSUE_BUILD_ID|ELFCHECK_ISSUE_WX_SEGMENT)
typedef struct {
 unsigned issues; int error_count, warning_count;
 uint16_t type, machine; uint64_t entry;
 unsigned phnum, load_segments, exec_segments;
 uint64_t load_bytes, min_vaddr, max_vaddr; int has_build_id;
} elfcheck_report_t;
int elfcheck_validate(const uint8_t *data,size_t size,elfcheck_report_t *report);
const char *elfcheck_issue_name(unsigned bit);
int elfcheck_format_report(const elfcheck_report_t *r,char *buf,size_t n);
#endif
