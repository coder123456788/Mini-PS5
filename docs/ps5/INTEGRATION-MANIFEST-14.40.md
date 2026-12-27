# Mini-PS5 integration manifest — PS5 Slim 14.40 (2026-12-27)

Baseline: Mini-PS5 `19e4e5d` readiness audit. Nothing here was run on a
console; no deployment steps. Firmware stays 14.40. This manifest pins
what would be integrated, its licence, and its evidence level. It is
not a test result on retail hardware and not a turnkey chain.

## Pinned components

| Component | Pinned ref | Licence | Evidence for Slim 14.40 | Gap |
|---|---|---|---|---|
| ElNino entry | BreadJS/elnino `e58691e` (2026-12-25); HEAD moved to `c8f63be` by 2026-12-27, not adopted | GPL-3.0 | Porter-tested end-to-end on retail Slim 14.40 (external) | Not in Mini-PS5; success rate / SKU unknown; newer HEAD unreviewed |
| elfldr | ps5-payload-dev/elfldr `569a642` | GPL-3.0 | ElNino ships a patched `elfldr.elf` (sha256 `64f883bd…bea5`, patched for 14.40 in ElNino `6047542`) | Shipped binary is not proven built from pinned upstream; do not vendor the binary |
| Payload Manager | itsPLK/ps5-payload-manager `f4f014e` (v0.6.6 changelog) | GPL-3.0 | ElNino ships `payloads/pldmgr_v0.6.6.elf` (sha256 `a8034055…39f`) | Same binary-provenance gap as elfldr |
| kstuff (Fenix46) | Fenix46/kstuff-ng-14.xx `a71eb42` | GPL-3.0 | v0.1.3 porter-tested 14.40; HEAD not documented retail-14.40-verified | Retail verification of HEAD still missing (see build below) |
| ReSo72 ELF | author build | none found | Author-reported retail 14.40 | Do not redistribute bare; no licence |
| PS5 Payload SDK | ps5-payload-dev/sdk `dfcd88c` | GPL-3.0 | Build dependency only | — |
| ps5-linux-loader | `14276a7` (2026-11-28) | GPL-3.0 | Supports selected firmwares to 13.60 only | No HV escape for 14.40; Linux blocked |
| Own homebrew starter | in Mini-PS5, off-console | repo licence | Builds/tests off-console (Mini PS4 host-measured) | No PS5 payload target yet |

No unlicensed component is vendored. elfldr/Payload Manager are pinned
by upstream repo/commit/licence only; the binaries ElNino ships are
recorded by hash, not copied into Mini-PS5.

## Reproducible kstuff build (offline, 2026-12-27)

Environment: Ubuntu 24.04 userland; clang/lld/llvm 18.1.3
(1ubuntu1), nasm 2.16.01, yasm 1.3.0, extracted from noble .debs into a
scratch toolchain (apt lists were locked by a system replay; .deb
extraction is equivalent content, different install path). SDK
`dfcd88c` built and installed to a scratch `PS5_PAYLOAD_SDK`;
SQLite 3.46.1 amalgamation zip sha256-verified
(`77823cb1…5784`) and built into the SDK per Fenix46 CI
(`.github/workflows/build.yml` at `a71eb42`). BearSSL and isa-l_crypto
submodules verified present at pinned commits.

Commands (CI recipe): SDK `make DESTDIR=<sdk> install` → SQLite
compile/archive into SDK → in Fenix46 tree at `a71eb42`,
`git clean -fdx -e module` → `make -j$(nproc)` (defaults: no-TF/P2/P3
on). Repeated twice from clean Fenix46 trees, same SDK install and
build directory.

Result: both builds exit 0; `kstuff.elf` ELF64 x86-64, 2,031,528
bytes, sha256
`801743c4d4f075362c3a9a9da7b74aeaac8b79c90f6f874b95b68d0337ce4738`
for build 1 and build 2; `cmp` identical. The ELF is not distributed
from Mini-PS5; only its hash is recorded.

Caveats: reproducibility is shown for same-directory, same-SDK-install
rebuilds, not across machines or paths. A successful build does not
verify HEAD on retail 14.40, and kstuff provides neither the initial
exploit nor hypervisor access. Linux boot remains blocked (loader
≤13.60, no 14.40 HV escape).

## Remaining gaps / safest next milestone

1. Review ElNino `c8f63be` vs pinned `e58691e` before adopting.
2. Binary provenance for shipped elfldr/pldmgr ELFs (build from pinned
   upstreams and compare, or keep hash-only record).
3. Explicit decision before any retail session; none has happened.
