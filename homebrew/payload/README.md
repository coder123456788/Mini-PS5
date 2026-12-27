# Mini PS5 homebrew payload

The project's own payload target: a small read-only ELF that queries
the hardware model name and CPU temperature and shows them in a
system notification. Original code; no files written, no settings
changed, nothing installed.

This gives Mini PS5 a homebrew artefact it builds itself, instead
of only auditing other people's binaries. It is not a jailbreak,
not hypervisor access and not Linux progress.

## Status

- Source verified: yes, in this directory.
- Build verified: yes, offline, two clean builds from different
  directory paths produced byte-identical output (below).
- Host tests: `make test` covers message formatting plus arena/diag use.
- Cycle 3: payload-side arena + diagnostics ring integrated
  (`../starter/src/arena.*`, `diag.*`; static caller-owned storage,
  read-only behaviour unchanged).
- Console verified: **no**. It has not been run on a retail
  console. Interface assumptions (notification request layout,
  `sceKernelGetHwModelName`, `sceKernelGetCpuTemperature` via
  `-lkernel_sys`) come from the pinned SDK's public samples.

## Pinned build inputs

- SDK: ps5-payload-dev/sdk at
  `dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0` (GPL-3.0), the same
  pin the integration manifest records.
- Compiler: clang/lld 18.1.3, selected through `LLVM_CONFIG`
  because the SDK wrapper otherwise picks the newest llvm-config
  on PATH.
- Flags: `-O2 -Wall -Wextra -Werror`, path prefix maps,
  `-Wl,--build-id=none` (see Makefile).

## Build

```sh
PS5_PAYLOAD_SDK=/path/to/sdk \
LLVM_CONFIG=/usr/lib/llvm-18/bin/llvm-config make
make test   # host tests, no SDK needed
```

## Recorded build result

Built 2026-12-27 with the inputs above:

- `mini-ps5-payload.elf`, 111,864 bytes, ELF64 x86-64 PIE.
- SHA-256:
  `e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54`
  (cycle 3, arena/diag integrated; previous `3d1c8f65…62ff`)
- Second clean build from a different path: identical hash,
  `cmp` byte-identical. Same machine and SDK install, so
  cross-machine reproducibility is not yet claimed.

The ELF itself is not committed; rebuild it from source and
compare the hash.
