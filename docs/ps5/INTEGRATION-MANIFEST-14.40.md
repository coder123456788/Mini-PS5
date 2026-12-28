# Mini-PS5 integration manifest — PS5 Slim 14.40 (2026-12-27)

Baseline: Mini-PS5 `19e4e5d` readiness audit. Nothing here was run on a
console; no deployment steps. Firmware stays 14.40. This manifest pins
what would be integrated, its licence, and its evidence level. It is
not a test result on retail hardware and not a turnkey chain.

## Pinned components

| Component | Pinned ref | Licence | Evidence for Slim 14.40 | Gap |
|---|---|---|---|---|
| ElNino entry | BreadJS/elnino `e58691e` (2026-12-25); HEAD `c8f63be` reviewed 2026-12-27, not adopted (see below) | GPL-3.0 | Porter-tested end-to-end on retail Slim 14.40 (external) | Not in Mini-PS5; success rate / SKU unknown; newer HEAD unreviewed |
| elfldr | ps5-payload-dev/elfldr `569a642` | GPL-3.0 | ElNino ships a patched `elfldr.elf` (sha256 `64f883bd…bea5`, patched for 14.40 in ElNino `6047542`) | Own build from pin: same size/layout, hash differs (see below); do not vendor shipped binary |
| Payload Manager | itsPLK/ps5-payload-manager `f4f014e` (v0.6.6 changelog) | GPL-3.0 | ElNino ships `payloads/pldmgr_v0.6.6.elf` (sha256 `a8034055…39f`) | Shipped title string confirms `f4f014e`; own build same size, hash differs (build-date embedded) |
| kstuff (Fenix46) | Fenix46/kstuff-ng-14.xx `bab8b0e` (tag v0.1.3, re-pinned 2026-12-27; HEAD `a71eb42` superseded as pin) | GPL-3.0 | Porter ELF (v0.1.3 + ReSo72 patches) author-reported retail 14.40 | Pure v0.1.3 build not artefact-identical to porter ELF; deterministic-recipe hash `8611b0d0…7002` reproducible across build paths — see below |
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

## ElNino HEAD review: `e58691e` -> `c8f63be` (2026-12-27)

8 commits / 3 merged PRs, 5 files, +6,251/-354 (mostly
`src/native/boot.fast.js` unrolled retry blocks). Changes: fd-table
reclaim hardening + in-run retry on `P12FD_ENTRY_MISS`, CPU-affinity
pin, FontRanges spray release (OOM), batched beacon telemetry,
restart message, `start.sh` shebang. Shipped `elfldr.elf` /
`pldmgr_v0.6.6.elf` unchanged (hashes above re-verified).

Evidence: retry path author-tested on 14.23 only, explicitly still
needs a real miss run on other firmwares; no 14.40 test evidence for
the new HEAD. Decision: **do not adopt yet**. Keep `e58691e` as the
porter-tested 14.40 pin; track `c8f63be` as candidate pending
14.40-specific evidence. Adopting would trade tested-for-14.40 for
stability claims tested elsewhere.

## elfldr / Payload Manager provenance builds (offline, 2026-12-27)

Same scratch toolchain/SDK as kstuff build (clang/lld 18.1.3,
SDK `dfcd88c`). Payload Manager deps per its `build_deps.sh`
(libmicrohttpd 1.0.1, mbedTLS 3.6.0, libcurl 8.18.0) built into the
scratch SDK; frontend built with npm (embeds commit + build date in
title, so exact-hash reproduction is impossible by design).

| Artefact | Own build | ElNino shipped | Match |
|---|---|---|---|
| elfldr `569a642` | 394,480 B, sha256 `965b35dc…01a3` | 394,480 B, `64f883bd…bea5` | Size/section layout identical (`.rodata` same size/offset; `.text` differs 0x90 B); hash differs |
| pldmgr `f4f014e` | 2,845,144 B, sha256 `10807ccd…90e` | 2,845,144 B, `a8034055…39f` | Size/layout identical (`.text` differs 0x20 B); shipped title string reads `f4f014e, built at 2026-12-05` — exact pin confirmed |

Interpretation: shipped binaries are consistent with builds of the
pinned sources plus ElNino's 14.40 byte patches (`6047542`, same-size
patch) and build-environment differences (SDK vintage, embedded
date/CA bundle, build path — elfldr hash changed when rebuilt from a
different directory, so cross-path reproducibility is not claimed).
Provenance gap narrowed from "unknown origin" to "pinned source +
documented patch, not bit-identical". Binaries still not vendored;
hashes only. Nothing run on a console.

## Remaining gaps / safest next milestone

1. ElNino `c8f63be` adoption pending 14.40-specific evidence.
2. Fenix46 HEAD retail-14.40 verification still missing; HV/Linux
   still blocked (loader <=13.60).
3. Explicit decision before any retail session; none has happened.

## Readiness verification (2026-12-27, from 8bf953e)

See `READINESS-VERIFICATION-14.40.md`. Verdict: **NO-GO** for exact-chain
14.40 compatibility claim. Interfaces align statically (ELF64 x86-64
ET_DYN, elfldr payload args match kstuff, pldmgr streams .elf to
elfldr port 9021, filename-only identification, no hash/firmware
handshake). Blocker: Fenix46 a71eb42 no documented retail 14.40 test;
v0.1.3 evidence not transferred. HV/Linux missing.

## kstuff re-pin to v0.1.3 (2026-12-27, from c6e2fe8)

Decision: re-pin kstuff from Fenix46 HEAD `a71eb42` (no documented
retail-14.40 test) to porter-tested v0.1.3. Exact ref verified:
tag `v0.1.3` = `bab8b0e14c30247c9fcff79f7b63958a51727d33`
(2026-12-25), GPL-3.0, `src/core/offsets/14_40.h` and
`shellcore_patches/14_40.h` present. Submodules BearSSL `7bea48e`,
isa-l_crypto `e9560ce`.

Double clean build offline (clang/lld 18.1.3 noble .deb extraction,
nasm 2.16.01, yasm 1.3.0, SDK `dfcd88c`, SQLite 3.46.1
sha256-verified, CI recipe, defaults P2/P3/ShellCore on, same
directory/SDK): both exit 0, ELF64 x86-64, 2,032,912 bytes.
Hashes **differ**: build1
`8f71b7d99fcb88a2bbbd630853be414bcd1007708c5bc2b3f35389b8ee0b17dd`,
build2
`52eec072b0774703245424493b01e7abbdad75a95497e9c3c53df4449593c038`.
Only 16 bytes differ, all inside `.note.gnu.build-id`
(offset 0x19c420); zeroing them makes the ELFs byte-identical.
Fixed `SOURCE_DATE_EPOCH` did not help (builds 3/4 also differ only
there). So v0.1.3 content is reproducible, its default-recipe hash
is not; do not claim hash reproducibility for this pin. (HEAD
`a71eb42` double-build hash `801743c4…4738` remains recorded above.)

Provenance vs ReSo72 porter ELF: ReSo72 artefact is 2,032,824
bytes (88 B smaller), author-reported retail-14.40 verified,
no LICENSE, not redistributed. It is **not** pure `bab8b0e`:
`bab8b0e` predates ReSo72's shared-area fix (`0ccc276`, merged
`d1aa8fc` in HEAD), which the porter build applied as a patch.
So re-pinning narrows the gap but does not close it: our clean
GPL-3.0 v0.1.3 build is source-identical to the tested base,
not artefact-identical to the tested ELF.

Updated verdict: still **NO-GO** for exact-chain 14.40 claim,
closer than HEAD. Single blocker now: no documented retail-14.40
test of an unpatched, hash-identified v0.1.3 build (or of HEAD).
HV/Linux unchanged (loader <=13.60, no HV escape). Nothing run
on a console.

## Deterministic v0.1.3 build-id fix (2026-12-27, from c070e54)

The default-recipe hash instability above was the 16-byte
`.note.gnu.build-id`. Fixed recipe = CI recipe plus three documented
deviations, applied identically to both build trees (scratch copies
of `bab8b0e`, not upstream changes):

1. Link line: `-Wl,--build-id=none` appended to the `kstuff.elf`
   rule (removes the build-id note; elfldr loads ET_DYN payloads by
   program headers/relocations, not notes).
2. `-ffile-prefix-map=$PWD=.` and
   `-ffile-prefix-map=$PS5_PAYLOAD_SDK=/ps5-payload-sdk` via CC and
   HOSTCC wrappers (the embedded uelf/BearSSL debug info otherwise
   records the absolute build path; first cross-path attempt differed
   in size for exactly this reason).
3. `src/kelf.o` rule: yasm `-g dwarf2` dropped (DWARF embedded the
   absolute cwd into the embedded kelf blob; debug-only content).

Environment: clang/lld 18.1.3 noble .deb extraction, nasm 2.16.01,
yasm 1.3.0, SDK `dfcd88c` built/installed to scratch, SQLite 3.46.1
zip sha256-verified (`77823cb1…5784`) per CI. Two independent clean
builds (`git clean -fdx` incl. submodule trees) from different
directory paths/depths, same SDK install, defaults P2/P3/ShellCore:

- Build A and build B: both exit 0, ELF64 x86-64, 2,029,680 bytes,
  sha256
  `8611b0d0455a46b47aa44fb09e70a1faf29e3b1c83d0f2f4f6169a0a73637002`,
  `cmp` byte-identical, no build-id note, no embedded build path.

So the pinned v0.1.3 source now has a hash-identified artefact that
is reproducible across build paths on this machine/SDK install.
Cross-machine and cross-SDK-path reproducibility remain unproven
(SDK prefix-map is in the recipe but only one SDK install was used).
The deterministic ELF is not the porter ELF: it lacks ReSo72's
shared-area patch, the build-id note and kelf DWARF, and is
3,232 bytes smaller than the recorded default-recipe build. ELF not
distributed; hash only.

Verdict unchanged: **NO-GO** for exact-chain 14.40 claim. Single
blocker: no documented retail-14.40 test of this hash-identified
unpatched v0.1.3 build (or of HEAD). HV/Linux unchanged
(loader <=13.60, no HV escape). Nothing run on a console.

## Porter-binary verification (2026-12-27, from 0514cf9)

Original porter artefact identified: ReSo72/kstuff-1440 release
v1.0.0 `kstuff.elf`, 2,032,824 bytes, published SHA-256
`67baa70188b0949ea905c0090f4bc9f72e9baf39eae5c90e3e3fc8d4f272b4de`
(GitHub asset digest + `.sha256` sidecar). Downloaded to scratch
for comparison only and hash re-verified locally; not vendored or
redistributed (repo has no LICENSE; derived from GPL-3.0 Fenix46
tree, attribution unresolved for redistribution). Independent
public corroboration: Fenix46 issue #33 reports retail 14.40 use
of exactly this hash. Fenix46's own v0.1.3 release asset is a
different binary: 2,031,528 bytes, SHA-256
`c84ffeb09eb91c861d4a9ea523dd4c4c8237e04781242c1ec89237f33dd8b6b5`,
built by GitHub Actions.

Comparison with our deterministic build
(`8611b0d0455a46b47aa44fb09e70a1faf29e3b1c83d0f2f4f6169a0a73637002`,
2,029,680 bytes):

- Source: same v0.1.3 base `bab8b0e`, but porter binary includes
  ReSo72's shared-area patch (`0ccc276`) absent from our build.
- Compiler: porter ELF strings show clang-21.1.8; ours clang/lld
  18.1.3. Porter ELF carries a BuildID and embedded build path;
  ours deliberately has neither (deterministic recipe).
- Hash/size: all three binaries (porter, Fenix46 release, ours)
  differ in both.

Classification: **same source base, different binary**. Not an
exact hash match and not verified-equivalent provenance; matching
version label does not transfer the porter test result.

Verdict: **No** — we cannot establish our exact binary is the
one tested on retail Slim 14.40. Remaining blocker unchanged: no
documented retail-14.40 test of hash `8611b0d0…7002` (or of the
Fenix46 release hash). Next concrete step: external primary test
report naming our exact hash, or adopt the porter hash itself
with licence/attribution resolved — owner decision required
before any retail session.

## v0.1.3 + shared-area patch deterministic build (2026-12-27, from 07ecefc)

Built Fenix46 `0ccc276d10519ed834a787b8e6821fe87010e381`
(= v0.1.3 `bab8b0e` + ReSo72 shared-area fix, one file
`src/uelf/shared_area.h`, GPL-3.0) with the deterministic recipe
above (CI recipe + build-id=none, file-prefix-maps via CC/HOSTCC
wrappers, yasm dwarf2 dropped; clang/lld 18.1.3 noble .deb
extraction with `LLVM_CONFIG` pinned to the 18 toolchain so the
SDK does not pick up a newer system LLVM, nasm 2.16.01, yasm
1.3.0, SDK `dfcd88c`, SQLite 3.46.1 sha256-verified, defaults
P2=1/P3=1/ShellCore enabled, HOSTCC=gcc). Two independent clean
builds (including submodule trees) from different directory
paths/depths, same SDK install:

- Both exit 0, ELF64 x86-64 ET_DYN, 2,028,376 bytes, sha256
  `e455ad249be67c3a4f3651c8ddd49c342108306dc2c4b482678ac13bac574c0a`,
  `cmp` byte-identical, no build-id note, no embedded build path.
  (Hash differs from the earlier `8611b0d0…7002` recording because
  toolchain provisioning differed — LLVM_CONFIG pin and fully
  clean submodule trees; that recording stays as-is above.)

Key finding: under the porter/CI flags (P2=1, P3=1) the
shared-area patch is a **byte-level no-op** — `SHARED_AREA_SIZE`
is already 16384 via `KSTUFF_FPKG_P2 || KSTUFF_FSELF_P3`, so
building unpatched `bab8b0e` with the same recipe produced the
identical hash `e455ad24…c0a` (`cmp` identical). The patch only
changes behaviour for minimal no-TF builds with P2=P3=0. So the
patched and unpatched deterministic artefacts are the same binary;
adopting the patch does not move our artefact closer to the
porter ELF under these flags.

Source equivalence vs porter: porter `patches/14_40.h` is
byte-identical to `bab8b0e:src/core/offsets/14_40.h`, and porter
`patches/shared_area-no-tf-size.patch` is exactly the `0ccc276`
change. Porter build flags (`build.sh`:
`KSTUFF_DIAG_SKIP_SHELLCORE=0 KSTUFF_FPKG_P2=1 KSTUFF_FSELF_P3=1`)
match our defaults. Functional markers match (14.40 profile,
ShellCore patch strings). Remaining differences are toolchain
only: porter ELF (2,032,824 B, `67baa701…2b4de`, re-verified in
scratch then deleted, not redistributed) carries a BuildID,
embedded build path, and clang 21.1.8/22.1.2 comment strings;
ours is clang 18.1.3, deterministic, 4,448 B smaller.

Classification unchanged: **same source + same flags, different
binary** (toolchain/provenance difference, not source). Verdict
unchanged **NO-GO** for exact-chain 14.40 claim. Single blocker:
no documented retail-14.40 test of hash `e455ad24…c0a`. HV/Linux
unchanged (loader <=13.60, no HV escape). Nothing run on a
console; ELF not distributed, hash only.

## Porter-binary reproduction attempt with Clang 21 (2026-12-27, from a15e36f)

Public porter evidence (ReSo72/kstuff-1440 README + build.sh):
WSL/Ubuntu, `/usr/lib/llvm-21/bin/ld.lld`, PS5 Payload SDK v0.50
at `/opt/ps5-payload-sdk`, SQLite 3.46.1 in SDK, flags
`KSTUFF_DIAG_SKIP_SHELLCORE=0 KSTUFF_FPKG_P2=1 KSTUFF_FSELF_P3=1`,
source `bab8b0e` + shared-area patch. Porter ELF comment strings
clang 21.1.8 / 22.1.2 (recorded earlier).

Provisioned isolated (existing Clang 18 setup untouched):
clang/lld/llvm 21.1.8 from apt.llvm.org noble pool
(`21.1.8~++20251221032922+2078da43e25a-1~exp1~20251221153059.70`,
.deb extraction, no system install), SDK v0.50 release zip
sha256 `2993a69e52fea04a32bf1753318fc60b3f918ab635bdf946870e7d1849557bb2`
(tag `4122b71`), SQLite 3.46.1 built into SDK per Fenix46 CI
recipe, nasm 2.16.01, yasm 1.3.0, HOSTCC gcc 13.3.0.
Source Fenix46 `0ccc276` (= `bab8b0e` + shared-area patch).
`FPKG_A53_LD` pointed at llvm-21 `ld.lld` per porter recipe;
`LLVM_CONFIG` pinned to the 21 toolchain.

Two clean builds in separate directories, porter flags, both
exit 0, ELF64 x86-64, 2,032,920 bytes:

- Build A sha256
  `de91ab2c176123144af17eafe1ffb10f265c664127909452ed1fe5a66fd27182`
- Build B sha256
  `982597e97dad5211b1149e210111f77f91a8ff14d3f2ad922e9738c974de518d`
- A vs B differ in 57 bytes: embedded build path + BuildID
  (porter recipe is not path-deterministic; no forcing applied).
- Neither matches porter `67baa701…2b4de` (2,032,824 B,
  96 B smaller than ours).

Our ELF comment strings now match porter's recorded pair:
clang 21.1.8 (main compile) and clang 22.1.2 (SDK v0.50
prebuilt libraries) — confirming SDK v0.50, not `dfcd88c`, is
the porter SDK vintage. Remaining discrepancies: (1) porter
README states a ReSo72 notification string is embedded in the
porter ELF; no such string exists in pinned source or our
build, i.e. an undocumented branding patch; (2) porter build
path embedded in ELF is unpublished, and the recipe embeds it;
(3) HOSTCC gcc version unpublished (WSL Ubuntu release unknown;
ours 13.3.0; HOSTCC=clang variant was 2,024,648 B, far off, so
gcc is right in kind); (4) nasm/yasm versions unpublished.

Verdict: **No** — exact porter hash not independently
reproduced, and not reproducible from public evidence alone
(branding patch + build path + host gcc version missing).
Classification unchanged: same source + flags + compiler/SDK
vintage, different binary. NO-GO unchanged; blocker remains no
documented retail-14.40 test of our hash-identified build.
Next concrete step: porter publishes build path, host gcc
version and branding patch, or external test report naming our
deterministic hash `e455ad24…c0a`. Nothing run on a console;
porter binary not redistributed.

## Porter provenance recovery (2026-12-27, from c31e18b)

See docs/ps5/PORTER-PROVENANCE-14.40.md. Public check: porter repo
9 commits/1 tag/no issues/no CI/no LICENSE; v1.0.0 tag predates
branding + ShellCore rebuilds that produced current ELF. Missing:
branding diff, build path, host gcc, nasm/yasm versions. Draft
porter request prepared, not sent. No rebuild (no new inputs).
Verdict NO-GO unchanged.

## Cross-machine deterministic CI script (2026-12-27, from f0eec0a)

Added `tools/reproducible-kstuff/build.sh` (+ README and a
`workflow.yml` copy for the owner to place in
`.github/workflows/reproducible-kstuff.yml`; workflow files cannot
be pushed by the GitHub App). The script implements the documented
deterministic recipe end to end from pinned sources (Fenix46
`0ccc276`, SDK `dfcd88c`, SQLite 3.46.1 sha256-verified,
clang/lld/llvm 18.1.3, nasm 2.16.01, yasm 1.3.0, gcc 13.3,
P2/P3/ShellCore defaults, three deviations on the scratch clone)
and pins `LLVM_CONFIG` to an absolute llvm-config-18 path (the SDK
otherwise prefers the newest llvm-config on PATH).

Local result: deterministic hash
`8b0a306c6a7440df5aa9e6ccdda7618866232d1448b93ea3b3bcec59ec5a3d05`,
2,028,392 bytes — identical across different build paths/depths,
serial vs parallel make, and extracted-.deb vs apt-installed
toolchain. This is 16 bytes larger than the earlier recorded
`e455ad24…c0a` (2,028,376 B): the documented recipe as written
does not reproduce that recording, which must have had one further
undocumented provisioning difference. The script therefore pins
`8b0a306c…`, the hash it actually reproduces; the e455ad24
recording stays above as-is. Cross-machine reproducibility of
`8b0a306c…` is exactly what the GitHub Actions workflow will test
on a clean ubuntu-24.04 runner once the owner adds it; until that
run is green it remains unproven. Verdict NO-GO unchanged; blocker
remains no documented retail-14.40 test of an exact hash. Nothing
run on a console; ELF not distributed.

## Workflow added; cross-machine run triggered by this change

Owner added the workflow as `.github/workflows/kstuff.yml`
(commit `c9cc549`, "Add GitHub Actions workflow for reproducible
kstuff"), verified present and active via the GitHub API
(workflow "Reproducible kstuff", ubuntu-24.04, contents:read).
Main CI run on `c9cc549` completed success. The reproducible
workflow itself had not run yet at verification time: its push
path filter (`tools/reproducible-kstuff/**`) did not match the
workflow-file-only commit. This change touches
`tools/reproducible-kstuff/README.md`, which triggers it; a green
run proves a clean GitHub runner reproduces `8b0a306c…`
cross-machine. Until that run is observed green, cross-machine
reproducibility remains unproven and verdict NO-GO is unchanged.

First reproducible-workflow run (52101292240, on `3c35c7c`):
completed failure at the build/hash step; main CI on same commit
green. Cross-machine `8b0a306c…` therefore NOT yet proven.
build.sh now emits the runner's actual size/hash/tool versions as
a workflow annotation on mismatch so the next run identifies the
difference instead of failing silently.

Second run (52101983891) annotation: size 2,028,392 (same),
sha256 `b3df188d…e989`, clang 18.1.3 / gcc 13.3.0 / nasm 2.16.01 /
yasm 1.3.0 — same versions, different hash. Local re-run of
build.sh twice gave a third hash, `894cab99…f397`, byte-identical
between the two local runs. So the recipe is deterministic on one
machine but environment-sensitive across machines/installs;
`8b0a306c…` is not cross-machine reproduced. Next diagnostic:
per-section hash comparison (runner vs local) to isolate which
component varies. Verdict NO-GO unchanged.

## Cycle 3: cross-machine reproducibility root cause + fix (2026-12-27, from 9018257)

Byte comparison of two local builds (short vs long work path):
same size 2,028,392 B, 1,602,486 differing bytes, `.text` 16 B
larger in one, entry shifted 16 B, `.bss` compensating. Every
object/archive and SDK library was byte-identical; only the link
command's object order differed. Cause: upstream Makefile
`SRC := $(shell find src -name '*.c' ...)` inherits filesystem
readdir order, so link order varies by clone location/machine.
That explains all three unsorted hashes: local `894cab99…f397`,
GitHub runner `b3df188d…e989`, another local order `8b0a306c…`,
all 2,028,392 B with identical toolchain versions (clang 18.1.3,
gcc 13.3.0, nasm 2.16.01, yasm 1.3.0). Timestamps/build-id/paths
were already pinned and were not the cause.

Fix (deviation 4, scratch clone only): `SRC := $(sort $(shell
find ...))`. Sorted order reproduces the originally recorded
deterministic artefact exactly: sha256
`e455ad249be67c3a4f3651c8ddd49c342108306dc2c4b482678ac13bac574c0a`,
2,028,376 B. Two clean local builds from different paths
(`/tmp/a2`, `~/workspace/cycle3-second-clean-build`) both
REPRODUCED, `cmp` byte-identical. Regression test
`tools/reproducible-kstuff/test_build_inputs.sh` pins inputs and
the sort transform. Cross-machine reproducibility is NOT claimed
until the GitHub Actions run on this change is observed green.
Verdict NO-GO unchanged: no documented retail-14.40 test of this
exact hash; CI results are not console verification. Nothing run
on a console; ELF not distributed.

Parallel original component: payload-side arena + diagnostics
ring integration (`homebrew/payload/`, static caller-owned
storage, read-only behaviour unchanged), host tests pass,
payload ELF 111,864 B sha256
`e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54`
identical across two SDK installs/paths. Console-verified
2026-12-28 (see owner retail observation below).

Actions run on cycle-3 commit `dcdb33d` (52104037985): main CI
green; reproducible workflow failed with correct size 2,028,376 B
but runner hash `698e12e8…0da4` vs local `e455ad24…c0a` — SRC
sort fixed size/layout, one find-order input remained: BearSSL
archive creation (`find build/obj -name '*.o' -exec ar crs {} +`).
Deviation 5 sorts archive members (`LC_ALL=C sort | xargs ar`);
local clean build still reproduces `e455ad24…c0a` exactly.
Mismatch diagnostics annotation added (section sizes, BearSSL
member-order hash, object hash). Cross-machine claim still
pending a green Actions run on the deviation-5 change.

Deviation 5 pushed as `cdb96d7`. Actions run 52115538374
(Reproducible kstuff) completed **success** on `cdb96d7`, and
main CI run 52115538356 also green: the GitHub runner reproduced
sha256 `e455ad249be67c3a4f3651c8ddd49c342108306dc2c4b482678ac13bac574c0a`
exactly. Cross-machine reproducibility of the deterministic
kstuff build is now proven (local + clean GitHub runner, same
pinned inputs). This is build reproducibility only — not PS5
compatibility, not retail-console verification; verdict remains
NO-GO for an exact-chain 14.40 claim until a documented retail
14.40 test of this exact hash exists.

## Owner retail observation (2026-12-28)

First owner retail data point recorded in
`docs/ps5/VERIFICATION-2026-12-28.md`: Payload Manager present on
the target PS5 Slim, firmware confirmed still 14.40,
`payload.elf`/`pldmgr.elf`/`elfldr.elf` shown running, and
PKG-Manager v1.5.1 / BFpilot v0.5.2 / ps5-homeassistant v0.3.0
shown with green checks. Artefact identity resolved the same
evening: the owner-supplied `kstuff.elf` reported launching on the
console is 2,032,824 bytes with SHA-256
`67baa70188b0949ea905c0090f4bc9f72e9baf39eae5c90e3e3fc8d4f272b4de`,
an exact match to the ReSo72 porter artefact recorded in
`PORTER-PROVENANCE-14.40.md` (hash only; the ELF is not vendored,
no licence). So the porter artefact is documented launching on
the owner's retail Slim 14.40 per owner report plus hash match.
A console notification at approximately 18:10 Europe/Bucharest
("Debug: FPKG patch installed successfully.") establishes the
FPKG patch installed on that console; it does not establish any
FPKG title install or launch. Entry chain source/version,
crash/retry history, success rate and FPKG title launch/install
result remain unreported. This does not
establish that Mini-PS5's reproducible hash `e455ad24…c0a` was
tested. Verdict NO-GO for that hash unchanged; no
hypervisor/Linux progress.

Addendum (same evening, ~18:57 Europe/Bucharest): the owner added
the Mini PS5 Payloads custom source (`payload-repo/payloads.json`)
to Payload Manager and installed/launched Mini PS5 Diagnostics
v0.1.0 from it on the retail Slim 14.40; notification read
"Mini PS5 payload: CFI-2016 B01Y, CPU 68 C". This console-verifies
the project's original read-only payload ELF (111,864 B, sha256
`e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54`,
hosted at `payload-repo/mini-ps5-payload.elf`, hash matching the
catalog checksum) via the Payload Manager repository route. It
does not verify the reproducible kstuff hash `e455ad24…c0a`, and
is not hypervisor/Linux progress; NO-GO verdict unchanged.
