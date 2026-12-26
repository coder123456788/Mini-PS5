# kstuff provenance — Fenix46 HEAD a71eb42 (2026-12-26)

kstuff is a post-exploit payload: no initial exploit, no hypervisor
access, no Linux compatibility claim. Mini-PS5 tooling stays separate.

## Exact upstream identity

- Repository: https://github.com/Fenix46/kstuff-ng-14.xx
- HEAD commit: `a71eb428c986a9f075dbed9390aa9678af6325c0`
  (2026-12-26 18:43 +0100, merge PR #31; 0.1.5 + rest-mode fixes)
- Tree hash: `9c3c0c9644bc212492701a7a92cb05ad6ff4df35`
- `git archive HEAD` (tar) sha256:
  `c0844fa874c1c899a44b129a1edc22c4caa491275a9b94dfacda1d9b6a3cd38f`
- `git archive --format=tar.gz HEAD` sha256:
  `6c83384a505000d2d8bc3b0696b952944528565ed50be0f2d9793c8e0f6c7175`
  (gzip container hash; tar hash above is the stable snapshot identity)
- File sha256: LICENSE `3972dc97…6986`, Makefile `9ccc031d…18c4`,
  README.md `e8efe686…ac1`, `src/core/offsets/14_40.h` `11db7466…592f`,
  `src/uelf/shared_area.h` `ba7c9c3b…21c45` (full values reproducible
  from the pinned commit; prefixes shown for readability)

## Contains ReSo72 fix + 0.1.4 performance work — verified by ancestry

- ReSo72 minimal no-TF shared-area fix: PR #13 merge `d1aa8fc`
  (commit `0ccc276`, `src/uelf/shared_area.h`) — ancestor of HEAD ✔
- 0.1.4 release `475ef35` — ancestor of HEAD ✔
- 0.1.4 perf `f422392` (alias-L2 FPKG install speedup, PR #17) and
  timing diagnostics `f1c5ebd` — ancestors of HEAD ✔
  (checked with `git merge-base --is-ancestor`, 2026-12-26)

## Licence / redistribution

- Fenix46 tree: GPL-3.0, LICENSE present at HEAD. Redistribution of
  source or built artefacts must carry GPL-3.0 terms, attribution and
  corresponding source.
- ReSo72/kstuff-1440: **no LICENSE file**. Its prebuilt ELF is NOT
  redistributed here or by Mini-PS5. Only its reported results and the
  merged PR #13 source fix (in the GPL-3.0 Fenix46 tree) are used.

## Verification status — three distinct things

1. **ReSo72 reported retail-14.40 verification**: ELF built from
   Fenix46 v0.1.3 `bab8b0e`, P2+P3+ShellCore; author reports FPKG/FSELF
   launch, 74/74 patch entries on retail 14.40. Reported, not ours.
2. **Fenix46 HEAD `a71eb42`**: 14.40 profile/offsets present, README
   lists 14.40 supported; retail-verified claims documented for
   14.23/14.10. HEAD itself not yet documented 14.40-verified.
3. **Our independently reproduced build**: **not reproduced.**
   `make` at HEAD fails immediately in this environment:
   `/opt/ps5-payload-sdk/toolchain/prospero.mk: No such file or directory`
   — PS5 Payload SDK absent, so no ELF artefact hash from us exists yet.
   Source snapshot hashes above are ours; build artefact provenance
   remains open until SDK version + submodule commits + compiler are
   pinned and a build is hashed.

## Reproducible-build checklist (open)

Pin: PS5 Payload SDK commit/version, BearSSL + isa-l_crypto submodule
commits, clang version, exact flags (`KSTUFF_FPKG_P2=1
KSTUFF_FSELF_P3=1`, ShellCore on, matching ReSo72 recipe), then record
ELF sha256 + size and compare across two clean builds.

## Limitations

No initial jailbreak exploit, no hypervisor access, Linux boot
unchanged (HV crossing still missing). Inherited ≠ verified for HEAD
on 14.40 until hardware verification is published.
