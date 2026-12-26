# Mini PS5 — Homebrew Starter Framework

Portable C11 application framework for the Mini PS5 project
(PlayStation 5 Slim, firmware 14.40 research). **Off-console only:**
it builds and runs on Linux, Windows (MinGW) and macOS. It does not
run on, connect to, or modify a console, and contains no exploit,
payload or console SDK code.

Public Linux boot support currently covers selected firmwares up to
13.60; 14.00+ is unsupported. Nothing here assumes 14.40 can run
custom code today. The framework exists so application logic is ready
and tested before any platform layer exists.

## Modules

| Module | Purpose |
|---|---|
| `src/app.*` | Platform/firmware identity and greeting logic |
| `src/log.*` | Leveled logging with a replaceable sink; file sink with size-based rotation (`log_file_sink_open`, `log_sink_file`) |
| `src/config.*` | `key=value` config parsing (int/bool/string, last wins); load from disk with missing-file defaults fallback (`config_load_file`, `config_load_file_or_defaults`) |
| `src/input.*` | Button state, press/release edges, axis deadzone |
| `src/fb.*` | Caller-owned RGBA8888 framebuffer, rects, 5x7 bitmap text |
| `src/platform.*` | Platform abstraction, firmware version parse/compare, firmware query stub (reports unknown off-console) |
| `src/hwinfo.*` | Two separate reports: documented PS5 Slim spec (labelled not-measured) and measured host-PC info (`hwinfo_host_query`, labelled host-measured / not a PS5) |
| `src/bootmedia.*` | Pure-logic checker for the Linux USB boot-partition layout (`bzImage`, `initrd.img`, `cmdline.txt`, `vram.txt`) over an in-memory listing; no filesystem calls |
| `src/hwcompat.*` | Pure-logic hardware compat checker: parses a `key: value` hardware report (host-measured or unverified text) and flags fields that differ from the documented PS5 Slim spec (documented-not-measured); matching is not PS5 detection |
| `tools/bootmedia_check.c` | CLI: scan a directory holding a copy of the boot partition and validate it with `bootmedia.*` |
| `tools/hwcompat_check.c` | CLI: compare a hardware report file (or this measured host) against the documented spec with `hwcompat.*` |
| `src/main.c` | Demo wiring all modules together |

Design rule: application modules (`app`, `input`, `fb`, `bootmedia`,
`hwcompat`) make no platform calls. The platform-facing modules
(`platform`, `hwinfo`, plus the file parts of `log`/`config` and the
`tools/` CLIs) are the only places that touch the host OS, and only
through documented, portable interfaces:

- **Host hwinfo** measures the PC the program runs on — never a
  console. Linux reads `/proc/cpuinfo`, `/proc/meminfo`,
  `/etc/os-release` and `uname(2)`; Windows uses
  `GetNativeSystemInfo`, `GlobalMemoryStatusEx`, `RtlGetVersion`
  and `PROCESSOR_IDENTIFIER`; other POSIX uses `uname(2)` +
  `sysconf()`. Fields that cannot be measured stay `unknown`/`0`.
  There is no PS5 detection: nothing off-console can detect one, so
  none is faked. The pure text parsers (`hwinfo_parse_cpuinfo`,
  `hwinfo_parse_meminfo`, `hwinfo_parse_os_release`) are unit-tested
  without a real `/proc`.
- **File logging** appends `[LEVEL] message` lines with portable
  stdio, flushing every write (boot logs must survive a crash).
  Rotation is size-based: when a line would exceed `max_bytes`, the
  log shifts to `path.1`, `path.2`, … keeping the configured number
  of backups (`0` truncates instead).
- **Config from disk** takes a caller-supplied path.
  `config_load_file` returns `-1` for a missing/unreadable file
  (config left untouched) and `-2` for a read/parse error;
  `config_load_file_or_defaults` parses built-in defaults only when
  the file is missing — a present-but-broken config is an error,
  not silently replaced.

- **Boot-media checking** validates a caller-supplied listing of the
  FAT32 boot partition against the layout in `docs/BOOT-MEDIA.md` /
  `docs/BOOT-CHAIN.md`: `bzImage` and `initrd.img` are required,
  `cmdline.txt`/`vram.txt` fall back to loader defaults when absent
  (warning; an error with `require_text_files`), sizes must be sane
  and fit the partition (500 MiB by default), and when the text
  contents are supplied the `root=LABEL=...` label and VRAM size
  (default `0x20000000` = 512 MB) are parsed and range-checked.
  Issues come back as a bitmask with separate error/warning counts.
  It checks layout only — it cannot make an unsupported firmware
  boot Linux.
- **Hardware compat checking** parses a `key: value` report in the
  format the `hwinfo` formatters emit (or `key=value`) and compares
  arch, CPU string/cores/threads, RAM, storage, GPU string and
  firmware against the documented PS5 Slim constants (x86_64,
  8c/16t Zen 2, 16384 MB, 1000 GB, RDNA 2 36 CU, firmware 14.40;
  RAM/storage match within a stated band because measured/usable
  figures differ from headline spec). The report side stays
  labelled host-measured or unverified text and the spec side
  documented-not-measured: a match is **not** PS5 detection, and a
  mismatch only means the report differs from the documented spec
  (useful for calibrating a rehearsal host), never that the host is
  faulty and never a reason to update firmware.

A future platform layer supplies raw input, presents framebuffer
pixels, and provides paths/sinks; application code stays unchanged.

## Build and test

```sh
make        # build mini-ps5-starter
make tools  # build bootmedia_check + hwcompat_check
make test   # unit tests: app + framework + platform/host + bootmedia
            # + hwcompat + CLI tools (temp fixtures, cleaned up)
make run    # run the demo (writes no files)
make clean
```

## CLI tools

```sh
./bootmedia_check [--strict] <directory>
./hwcompat_check [--strict] [report-file | -]
```

`bootmedia_check` scans a directory holding a copy of the FAT32
boot partition, prints a per-file PASS/WARN/FAIL line with the
reason for each of `bzImage`, `initrd.img`, `cmdline.txt` and
`vram.txt` (plus warnings for unknown extra files), then the
`bootmedia` summary and issue names. Missing `cmdline.txt` /
`vram.txt` is a warning because the loader has defaults;
`--strict` requires all four files and makes any warning fail.
It only reads the directory; it writes nothing.

`hwcompat_check` compares a hardware report file (`-` for stdin)
against the documented PS5 Slim spec, one line per field with
report value, documented value and `match` / `MISMATCH` /
`unknown`, keeping the host-measured vs documented-not-measured
distinction in the output. With no file it measures this host
(`hwinfo_host_query`) and compares that host-measured report —
a normal PC will mismatch, which is expected and informational.
`--strict` also fails on unknown (absent/unmeasured) fields.

Exit codes for both tools:

| Code | Meaning |
|---|---|
| `0` | Pass: boot-media layout valid / no compat mismatches (warnings and unknowns allowed unless `--strict`) |
| `1` | Validation failed: boot-media errors (or warnings under `--strict`) / compat mismatches (or unknowns under `--strict`) |
| `2` | Usage error, unreadable directory/report file, or a report with no recognised hardware fields |

The demo optionally takes a config file and a log file:

```sh
./mini-ps5-starter [config-file] [log-file]
./mini-ps5-starter my.cfg boot.log   # missing my.cfg -> built-in defaults
```

Windows (MinGW): `mingw32-make EXE=.exe test`

Everything builds with `-std=c11 -Wall -Wextra -Werror`. Tests cover
the boot-media checker (missing/empty/truncated/oversize files,
cmdline and vram parsing), the hardware compat checker (documented
and host-measured reports, tolerance bands, strict unknowns,
malformed/unknown keys, formatter round-trips), both CLI tools
end-to-end over temporary fixture directories/report files they
create and remove (pass, strict, bad-content, missing-file and
usage/IO exit codes), the host-info parsers and measured-host
report labelling, log rotation (including append accounting and `backups=0` truncation),
and config-from-disk with missing-file fallback.

## Principles

- Verify compatibility from primary sources; never assume support.
- Test off-console first; preserve firmware 14.40.
- Original code only.
