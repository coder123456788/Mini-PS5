# kstuff adoption audit — PS5 Slim 14.40 (2026-12-26)

Static audit only. No console run, no timings measured by us. kstuff is a
post-exploit payload: it provides neither the initial jailbreak exploit nor
hypervisor access, and nothing here changes the Linux-boot verdict (HV
crossing still missing).

## Repositories audited

| Repo | HEAD | Licence | 14.40 status |
|---|---|---|---|
| Fenix46/kstuff-ng-14.xx (ElKerninoStuff) | `a71eb428c986a9f075dbed9390aa9678af6325c0` (0.1.5 + rest-mode fixes) | GPL-3.0, LICENSE present | 14.40 in supported A53 profile list; `src/core/offsets/14_40.h`, `shellcore_patches/14_40.h` present. Retail-verified claims are for 14.23 (and 14.10 no-TF init); no explicit 14.40 hardware verification at HEAD |
| ReSo72/kstuff-1440 | `7e2db6f66cdc87249eee7e63984f680c1fd7f8d4` | **No LICENSE file** — do not redistribute its ELF/recipe without resolving GPL-3.0 attribution from the Fenix46 tree it derives from | Retail 14.40 verified by author: FPKG install/launch, FSELF exFAT launch, 74/74 FPKG patch entries, ShellCore patches, trophies demo |
| EchoStretch/kstuff-ng (upstream) | `b9748dca0b50b37d2bb3c3ce2aa7f8eed08885c8` v1.05 | GPL-3.0 | Declared 1.00–13.60; not a 14.40 baseline |

## Recommended baseline

- **Source baseline: Fenix46 `a71eb42`.** It contains ReSo72's minimal
  no-TF shared-area fix (PR #13, merged `d1aa8fc`), the 0.1.4 alias-L2
  performance work, and 0.1.5 rest-mode resume fixes (16 commits past
  v0.1.4 `475ef35`, 8 files). Adopting ReSo72's tree instead would fork
  away from all of that; ReSo72 is a build recipe + prebuilt ELF
  (2,032,824 bytes, sha256 verified locally against its `.sha256` file),
  not a source tree.
- **Verified reference: ReSo72 ELF from Fenix46 `bab8b0e` (v0.1.3)** with
  `KSTUFF_FPKG_P2=1 KSTUFF_FSELF_P3=1`, ShellCore on. This is the only
  artefact with explicit retail-14.40 end-to-end verification.
- **Gap:** Fenix46 HEAD is not yet documented as 14.40-verified. First
  adoption task is building HEAD with ReSo72's flags and verifying on
  14.40 hardware before claiming parity — until then, "inherited" ≠
  "verified" for anything past v0.1.3.

## Existing optimisations (do not duplicate)

- 0.1.4 (PR #17, `f422392` + timing diagnostics `f1c5ebd`): event-driven
  race spin instead of fixed 8 s spins, merged A53 pre-read, combined
  exec/dispatch readback, no redundant cache-eviction read. Author-measured
  FPKG patch install ≈51 s → ≈20 s on retail (firmware for that measurement
  not stated as 14.40; treat as indicative, not our benchmark).
- Upstream v1.05: ShellCore NPDRM ioctl pre-filtering, per-CPU firmware
  profile caching, reduced idle ShellUI polling (verified 4.03/13.60).
- 0.1.5: rest-mode resume worker fixes, resident-patch reuse on no-mount
  resume, fake-key handle generation stamping.

## Benchmark plan (separate phases, no fabricated numbers)

Use the built-in timing diagnostics (`f1c5ebd`) plus klog timestamps;
≥5 cold-boot runs per build, median + range, same console/firmware:

1. Startup: payload start → welcome notification.
2. Initialisation: welcome → FPKG-ready notification.
3. FPKG patch installation: bootstrap start → "FPKG patch installed
   successfully" (the ≈20 s phase above).
4. Homebrew launch: title launch → first frame / process start, FPKG and
   FSELF separately.
Static proxies until hardware runs exist: ELF size, profile/offset table
presence, diagnostic log coverage. Compare v0.1.3-recipe build vs HEAD
build, identical flags.

## Three highest-value improvements

1. **Verify Fenix46 HEAD on retail 14.40** with ReSo72's exact flags;
   publish result + ELF sha256. Closes the inherited-vs-verified gap.
2. **Reproducible build pinning**: SDK version, BearSSL/isa-l_crypto
   submodule commits, compiler — ReSo72's recipe leaves these floating.
3. **Phase timing report** from existing diagnostics across the four
   phases above, so future optimisation targets measured hotspots
   (likely still alias-L2 bootstrap) instead of guessing.

## Inherited / verified / missing

- Inherited: FPKG/FSELF patching, no-TF path, alias-L2 bootstrap,
  ShellCore patches, rest-mode handling, 14.40 offsets/profile.
- Independently verified by us: source presence, commit lineage, ELF
  checksum match, licence presence/absence. No hardware behaviour.
- Missing: 14.40 verification of HEAD, our own timings, initial exploit
  (ElNino's job), hypervisor access, Linux boot. kstuff adoption does not
  move the HV boundary; Mini-PS5 tooling stays separate from the payload,
  GPL-3.0 attribution preserved for any imported code.
