# PS5 Linux Research

Research into Linux boot feasibility and homebrew development for PlayStation 5 Slim on firmware 14.40.

## Status

| Area | State |
|---|---|
| Firmware | 14.40, preserved |
| Homebrew entry | Publicly reported, early and unstable |
| Linux boot | Not supported on 14.40; public loader covers selected firmwares up to 13.60 |
| Hypervisor escape (14.40) | None publicly verified |
| Homebrew starter | Portable C11, builds and tests off-console |

## Repository layout

- `homebrew/starter/` — portable C11 starter with automated tests
- `notes/` — dated research notes with sources
- `linux/` — Linux bring-up planning
- `tools/` — helper scripts
- `docs/` — testing and project documentation

## Build and test

```sh
make -C homebrew/starter test
make -C homebrew/starter run
```

## Principles

- Verify compatibility from primary sources; never assume support.
- Separate confirmed facts, experimental results, and speculation.
- Test off-console first; preserve firmware 14.40.
- Original code only.
