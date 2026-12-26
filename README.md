# Mini PS5

Linux and homebrew research for PlayStation 5 Slim, firmware 14.40. Successor to Mini PS4.

## Status

| Area | State |
|---|---|
| Firmware | 14.40, preserved |
| Homebrew entry | Publicly reported, early and unstable |
| Linux boot | Not supported on 14.40; public loader covers selected firmwares up to 13.60 |
| Hypervisor escape (14.40) | None publicly verified |
| Homebrew starter | Portable C11, builds and tests off-console |

## Layout

- `homebrew/starter/` — portable C11 starter with tests
- `notes/` — dated research notes with sources
- `linux/` — Linux bring-up planning
- `tools/` — helper scripts
- `docs/` — testing and documentation

## Build and test

```sh
make -C homebrew/starter test
make -C homebrew/starter run
```

## Principles

Verify compatibility from primary sources. Separate confirmed facts, experimental results, and speculation. Test off-console first. Original code only.
