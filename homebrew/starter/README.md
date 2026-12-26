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
| `src/main.c` | Demo wiring all modules together |

Design rule: application modules (`app`, `input`, `fb`, `bootmedia`) make no
platform calls. The platform-facing modules (`platform`, `hwinfo`,
plus the file parts of `log`/`config`) are the only places that touch
the host OS, and only through documented, portable interfaces:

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

A future platform layer supplies raw input, presents framebuffer
pixels, and provides paths/sinks; application code stays unchanged.

## Build and test

```sh
make        # build mini-ps5-starter
make test   # unit tests: app + framework + platform/host + bootmedia
make run    # run the demo (writes no files)
make clean
```

The demo optionally takes a config file and a log file:

```sh
./mini-ps5-starter [config-file] [log-file]
./mini-ps5-starter my.cfg boot.log   # missing my.cfg -> built-in defaults
```

Windows (MinGW): `mingw32-make EXE=.exe test`

Everything builds with `-std=c11 -Wall -Wextra -Werror`. Tests cover
the boot-media checker (missing/empty/truncated/oversize files,
cmdline and vram parsing), the host-info parsers and measured-host
report labelling, log rotation (including append accounting and `backups=0` truncation),
and config-from-disk with missing-file fallback.

## Principles

- Verify compatibility from primary sources; never assume support.
- Test off-console first; preserve firmware 14.40.
- Original code only.
