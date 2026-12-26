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
| `src/log.*` | Leveled logging with a replaceable sink |
| `src/config.*` | `key=value` config parsing (int/bool/string, last wins) |
| `src/input.*` | Button state, press/release edges, axis deadzone |
| `src/fb.*` | Caller-owned RGBA8888 framebuffer, rects, 5x7 bitmap text |
| `src/platform.*` | Platform abstraction, firmware version parse/compare, firmware query stub (reports unknown off-console) |
| `src/hwinfo.*` | Hardware info struct + text report; documented PS5 Slim spec, labelled not-measured |
| `src/main.c` | Demo wiring all modules together |

Design rule: no module makes platform calls. A future platform layer
supplies raw input, presents framebuffer pixels, and provides a log
sink; application code stays unchanged.

## Build and test

```sh
make        # build mini-ps5-starter
make test   # unit tests: app + framework
make run    # run the demo
```

Windows (MinGW): `mingw32-make EXE=.exe test`

## Principles

- Verify compatibility from primary sources; never assume support.
- Test off-console first; preserve firmware 14.40.
- Original code only.
