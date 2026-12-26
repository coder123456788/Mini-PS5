# Mini PS4 Hardware Verification — 2026-12-26

Physical hardware test evidence recorded 2026-12-26 (Europe/Bucharest).

## Scope — read this first

This verifies the portable C11 framework and CLI tooling on **Mini PS4
(PS4 Linux)** only. It is **not** PS5 compatibility evidence, not a
PS5 jailbreak result, and not Linux boot evidence for the PS5 Slim on
firmware 14.40. PS4 test success must not be extrapolated to the PS5.
Firmware posture unchanged: preserve PS5 14.40, never update.

## What was run

On the physical Mini PS4, after pulling commit `28a00ac`
(`475ee94..28a00ac`, fast-forward, 22 files):

```sh
cd ~/Mini-PS5 && git pull && make -C homebrew/starter test
```

## Exact terminal output (test section)

```text
make: Entering directory '/home/user/Mini-PS5/homebrew/starter'
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_framework tests/test_framework.c src/app.c src/log.c src/config.c src/input.c src/fb.c src/platform.c src/hwinfo.c src/bootmedia.c src/hwcompat.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_hwcompat tests/test_hwcompat.c src/hwcompat.c src/hwinfo.c src/platform.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_cli tests/test_cli.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o bootmedia_check tools/bootmedia_check.c src/bootmedia.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o hwcompat_check tools/hwcompat_check.c src/hwcompat.c src/hwinfo.c src/platform.c
./test_app
all tests passed
./test_framework
framework tests passed
./test_platform
platform tests passed
./test_bootmedia
test_bootmedia: all tests passed
./test_hwcompat
test_hwcompat: all tests passed
./test_cli
test_cli: all tests passed
make: Leaving directory '/home/user/Mini-PS5/homebrew/starter'
```

## Result summary

| Suite | Result |
|---|---|
| test_app | passed |
| test_framework | passed |
| test_platform | passed |
| test_bootmedia | passed |
| test_hwcompat | all tests passed |
| test_cli | all tests passed |

Compiled with `-std=c11 -Wall -Wextra -Werror -O2`, no warnings.
This closes the Mini PS4 portion of issue #15; the Windows/MinGW
portion remains open (issue #2 / #15).

## What this proves / does not prove

Proves: framework, boot-media checker, hardware-compat checker and
CLI tools build and pass their test suites on real PS4 Linux hardware.

Does not prove: anything about PS5 Slim 14.40 — no jailbreak, no
hypervisor escape, no Linux boot, no PS5 hardware support. Those
remain gated on the research track in `docs/ps5/JAILBREAK-RESEARCH.md`
and `docs/ps5/MISSING-CAPABILITIES.md`.
