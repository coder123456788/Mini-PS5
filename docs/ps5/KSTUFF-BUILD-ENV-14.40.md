# kstuff reproducible build environment — Fenix46 a71eb42 (2026-12-26)

Post-exploit payload only: no initial exploit, no HV access, no Linux
claim. ReSo72 retail-14.40 verification remains author-reported;
Fenix46 HEAD is not documented retail-14.40-verified; our build is
not yet reproduced.

## Exact missing dependency (blocker)

PS5 Payload SDK, pinned by Fenix46 CI
(`.github/workflows/build.yml` at `a71eb42`):

- Repo: https://github.com/ps5-payload-dev/sdk (public, GPL-3.0;
  `include/freebsd` BSD-licensed)
- Pinned commit: `dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0`
  (master; includes 14.23 CRT offsets from `6dfb63e`)
- Latest release v0.50 (2026-11-19) predates 14.23; Makefile
  post-link patches it, but CI does not use it — pin master above.
- Makefile hard-requires `$(PS5_PAYLOAD_SDK)/toolchain/prospero.mk`
  (default `/opt/ps5-payload-sdk`), plus SDK `bin/prospero-clang`,
  `bin/clang`, `bin/llvm-objcopy`, `target/include` headers.
- This environment: SDK absent, also no clang-18/nasm/yasm. That is
  the whole blocker; nothing proprietary or access-gated is needed.

## All dependencies are public

| Dependency | Pin | Source |
|---|---|---|
| PS5 Payload SDK | `dfcd88c…` | github ps5-payload-dev/sdk, GPL-3.0 |
| SQLite amalgamation | 3.46.1, zip sha256 `77823cb1…e5784` | sqlite.org, public domain |
| BearSSL submodule | pinned in tree | bearssl.org git |
| isa-l_crypto submodule | pinned in tree | github intel/isa-l_crypto |
| Host tools | Ubuntu 24.04: build-essential binutils clang-18 lld-18 llvm-18 nasm yasm unzip | apt |

SQLite is compiled for PS5 in CI and installed into the SDK tree
(`libsqlite3.a` + `sqlite3.h`); it is a build step, not a download
of a proprietary component. No Sony SDK, keys or sprx files are
required by the CI recipe. A reproducible environment can therefore
be documented and scripted end-to-end from public sources without
distributing proprietary components; Mini-PS5 distributes only this
recipe, not the SDK.

## CI recipe (reference)

Ubuntu 24.04 → apt tools → clone SDK, checkout pinned commit,
`make DESTDIR=<sdk> install` → build SQLite 3.46.1 (hash-checked)
into SDK → verify submodule sentinels → `make -j` (defaults:
no-TF/P2/P3 on) → package.

## Artefact + hash procedure

- Artefact: `kstuff.elf` (ELF64, repo root; CI copies to
  `dist/kstuff.elf`) + `kstuff.elf.sha256` (sha256sum format).
- Verify: `sha256sum --check kstuff.elf.sha256`; sanity:
  `readelf -h kstuff.elf` shows ELF64.
- Reproducibility check still owed: two clean builds in the pinned
  environment, compare ELF sha256 + size, record both. Until then
  no artefact hash from us exists.

## Validated without SDK

Static only: CI/Makefile/README cross-checked at `a71eb42` (pins,
flags, artefact names agree); submodule URLs/sentinels present in
tree definition; Mini-PS5 framework tests unaffected. Compilation
itself not validated here (SDK + clang-18/nasm/yasm absent).

## Next action

Provision Ubuntu 24.04 env per CI recipe (public installs only),
build twice, record ELF hashes. Then retail-14.40 verification of
HEAD remains a separate hardware step — do not claim it from a
successful build.
