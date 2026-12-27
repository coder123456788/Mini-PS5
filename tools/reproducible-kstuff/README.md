# Reproducible kstuff build

`build.sh` rebuilds the deterministic kstuff artefact recorded in
`docs/ps5/INTEGRATION-MANIFEST-14.40.md` from pinned public sources:

- Fenix46/kstuff-ng-14.xx `0ccc276` (v0.1.3 `bab8b0e` + shared-area
  fix, GPL-3.0), submodules recursive
- PS5 Payload SDK `dfcd88c` (GPL-3.0), built from source
- SQLite 3.46.1 amalgamation, sha256-verified, built into the SDK
  per Fenix46 CI

Toolchain (Ubuntu 24.04): clang/lld/llvm 18.1.3, nasm 2.16.01,
yasm 1.3.0, gcc 13.3. Install with:

```sh
sudo apt-get install -y --no-install-recommends \
  build-essential binutils clang-18 lld-18 llvm-18 nasm yasm unzip
```

Then:

```sh
tools/reproducible-kstuff/build.sh [work-dir]
```

The script applies the five documented deterministic deviations to
its scratch clone only (build-id=none, file-prefix-maps via CC/HOSTCC
wrappers, yasm DWARF dropped, and SRC sorted — upstream
`$(shell find ...)` inherits filesystem readdir order, which
varied link order and hash by clone location/machine; cycle 3
root cause, objects byte-identical, .text shifted 16 B; and
BearSSL archive members sorted, same find-order issue), pins `LLVM_CONFIG=llvm-config-18`
(the SDK otherwise prefers the newest llvm-config on PATH), builds
with defaults P2=1/P3=1/ShellCore, and checks the result against the
script's hash
`e455ad249be67c3a4f3651c8ddd49c342108306dc2c4b482678ac13bac574c0a`
(2,028,376 bytes), the originally recorded deterministic hash.
Unsorted link orders produced `894cab99…` (local), `b3df188d…`
(GitHub runner) and `8b0a306c…` (another local order), all
2,028,392 bytes. Regression: `test_build_inputs.sh` (no network). It exits non-zero on mismatch and prints both
hashes. The ELF is not distributed by Mini-PS5; only hashes are
recorded.

`workflow.yml` in this directory is the GitHub Actions workflow that
runs the same script on a clean `ubuntu-24.04` runner — the
cross-machine check. It lives here as a copy because workflow files
must be added to `.github/workflows/` by the repository owner;
copy it to `.github/workflows/reproducible-kstuff.yml` to enable it.
A green run means a clean GitHub runner reproduces the recorded
hash; a red run prints the runner's hash for comparison. Either
result is evidence about cross-machine reproducibility — neither is
a retail-console test, and the readiness verdict stays NO-GO until
an exact hash is documented tested on retail Slim 14.40.

Workflow status: added by owner as `.github/workflows/kstuff.yml`
(commit `c9cc549`), active. Runs on unsorted recipe failed with
runner hash `b3df188d…`; after deviations 4+5 (sorted SRC and
BearSSL archive members) run 52115538374 on `cdb96d7` completed
success — clean GitHub runner reproduces `e455ad24…c0a`, so
cross-machine reproducibility is proven for this pinned recipe.
