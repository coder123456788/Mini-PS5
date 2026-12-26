# Testing on Mini PS4 (PS4 Linux)

The homebrew starter in `homebrew/starter/` is portable C11. It is
developed and tested off-console first (PC and CI), and the PS4
running Linux (Mini PS4, see [SETUP.md](SETUP.md)) serves as an
additional physical test host. Running the starter under PS4 Linux
proves the code builds and behaves on that host; it does not prove
anything about running on a PS5.

Status labels: **Verified** = recorded from an actual run;
**Hypothesis** = expected but not yet recorded; **Blocker** = known
problem preventing a step.

## Prerequisites

- A booted Mini PS4 Linux desktop (see [SETUP.md](SETUP.md) for the
  recorded setup), or any Linux/Windows PC for the off-console run.
- `git`, `make`, and a C11 compiler (`cc` by default; override with
  `CC=...` if needed).

## Reproduce

```sh
git clone <repository-url> Mini-PS5
cd Mini-PS5
make -C homebrew/starter test
make -C homebrew/starter run
make -C homebrew/starter clean
```

`make test` builds and runs three test binaries
(`test_app`, `test_framework`, `test_platform`). `make run` builds
and runs the starter demo. `make clean` removes the built binaries;
run it when finished so no build artifacts are left in the tree.

## Expected output

From `make -C homebrew/starter test` (Verified):

```text
all tests passed
framework tests passed
platform tests passed
```

From `make -C homebrew/starter run`, the deterministic lines
include (Verified):

```text
framebuffer: 320x180 checksum=ffddcc49
```

The framebuffer checksum is computed from a fixed scene, so it must
be `ffddcc49` on every host. A different value is a real regression,
not a host difference.

The run also prints two hardware reports, which must stay clearly
separate:

1. **Host report (host-measured)** — measured on the machine running
   the program. Fields: `host_os`, `host_os_version`, `host_arch`,
   `host_cpu`, `host_cpu_logical`, `host_ram_total_mb`,
   `host_ram_available_mb`, `host_class`, and a `source:` line
   stating it is host-measured and not a PS5. On Mini PS4 the
   recorded values include `host_cpu: AMD LVP2C-A0`,
   `host_cpu_logical: 8`, `host_ram_total_mb: 6922`, and
   `host_class: ps4-linux (host-measured)`. On a generic PC,
   `host_class` is `generic (host-measured)` and the CPU/RAM values
   are that PC's. RAM available varies between runs and is not a
   pass/fail criterion.
2. **PS5 report (documented spec)** — documented PS5 Slim
   specifications, ending with `source: documented-not-measured`.
   These values are identical on every host because nothing is
   measured from a console. If this report ever claims to be
   measured, that is a bug.

## Recorded physical test

- **Verified:** on 2026-12-26 the framework test was physically run
  on Mini PS4 (PS4 Linux). All three suites passed
  (`all tests passed`, `framework tests passed`,
  `platform tests passed`), the framebuffer checksum was
  `ffddcc49`, and the host report measured AMD LVP2C-A0,
  8 logical processors, 6922 MB RAM total.
- The `host_class: ps4-linux (host-measured)` line was added after
  that run; its appearance in a fresh Mini PS4 run is a
  **Hypothesis** until the next physical run is recorded. The
  classification logic itself is covered by unit tests in
  `homebrew/starter/tests/test_platform.c`.

## Recording results

For each physical run, record:

- Date, host (Mini PS4 / PC model), and repository commit
  (`git rev-parse --short HEAD`).
- Exact commands run and their full output, or at minimum the
  three `... tests passed` lines, the checksum line, and the host
  report fields.
- Pass/fail per suite, and for any failure the first error line
  (see below).
- Anything that differed from the expected output above, labelled
  Verified / Hypothesis / Blocker. Never record a physical test as
  performed unless it was actually run on the hardware.

## On failure

Capture the failing lines before changing anything:

```sh
make -C homebrew/starter test 2>&1 | grep -iE 'error|fail'
```

For a compiler error, keep the first error and the command that
produced it. Change one variable at a time, re-run the same command
to confirm the fix, and record both the failure and the fix. If the
checksum differs from `ffddcc49`, treat it as a regression in the
framebuffer/text code, not as a host quirk.
