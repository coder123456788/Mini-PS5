# PS5 Research Starter (off-console prototype)

Portable C11 hello-world for the PS5 Slim firmware 14.40 research
project. **This runs on a PC only** (Linux / Windows / macOS). It does
not run on, connect to, or modify a PS5. There is no exploit code, no
payload, and no console SDK code here.

## Why

Homebrew development skill-building while firmware 14.40 support is
unverified: public `ps5-linux-loader` supports selected firmwares up
to 13.60 and lists 14.00+ as unsupported (checked 2026-12-26), so
nothing here assumes the console can run custom code today.

Structure mirrors how a future homebrew app would be organised:

- `src/app.c` / `src/app.h` — pure logic, zero platform calls.
  Portable as-is; only a future platform layer would change.
- `src/main.c` — thin PC entry point (printf).
- `tests/test_app.c` — assert-based unit tests for the logic.

## Build & test

Linux / macOS / Mini PS4:

```bash
make        # build ps5-research-starter
make test   # build + run unit tests
make run    # run the starter
```

Windows (MinGW):

```bat
mingw32-make EXE=.exe
mingw32-make EXE=.exe test
```

Expected output:

```
Hello from PS5 research starter (running on linux, off-console prototype)
target firmware 14.40: yes
```

## Rules

- Console stays on 14.40, automatic updates off. No update, ever,
  without verified support evidence.
- Experiments happen off-console first (PC / Mini PS4).
- No turnkey exploit chain. Architecture study and legitimate
  development only.
