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

The script applies the three documented deterministic deviations to
its scratch clone only (build-id=none, file-prefix-maps via CC/HOSTCC
wrappers, yasm DWARF dropped), pins `LLVM_CONFIG=llvm-config-18`
(the SDK otherwise prefers the newest llvm-config on PATH), builds
with defaults P2=1/P3=1/ShellCore, and checks the result against the
script's hash
`8b0a306c6a7440df5aa9e6ccdda7618866232d1448b93ea3b3bcec59ec5a3d05`
(2,028,392 bytes). This is 16 bytes larger than the earlier
recorded `e455ad24…c0a`; implementing the documented recipe as
written yields `8b0a306c…` deterministically, so the earlier
recording had one further undocumented provisioning difference
(see manifest). It exits non-zero on mismatch and prints both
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
(commit `c9cc549`), active. This README change triggers its first
run (push path filter); green = clean runner reproduced `8b0a306c…`.
