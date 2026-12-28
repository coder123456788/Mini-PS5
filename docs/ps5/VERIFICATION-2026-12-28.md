# PS5 Slim 14.40 Owner Retail Observation — 2026-12-28

Owner-reported retail-console observation recorded 2026-12-28,
approximately 18:02–18:07 Europe/Bucharest.

## Scope — read this first

This is the project's first owner retail data point on the target
console. It records only what was shown and confirmed. It does
**not** identify the exact chain, source, version or artefact hash
used, does **not** prove that Mini-PS5's reproducible kstuff build
(sha256 `e455ad24…c0a`) was tested, and does **not** change the
NO-GO verdict for a defensible exact-chain 14.40 compatibility
claim (see `READINESS-VERIFICATION-14.40.md`). It is not
hypervisor-access evidence and not Linux boot progress. Firmware
posture unchanged: preserve 14.40, never update.

No deployment procedure is documented here.

## What was observed

- Console: PS5 Slim (project target unit).
- Firmware: owner confirmed the console is still on **14.40**.
- Payload Manager was shown installed/present on the console.
- An Active Processes view showed these processes running:
  - `payload.elf`
  - `pldmgr.elf`
  - `elfldr.elf`
- A Launch Payload view showed the following entries with green
  check marks:
  - PKG-Manager v1.5.1
  - BFpilot v0.5.2
  - ps5-homeassistant v0.3.0

## Ambiguous / not established

- The owner answered "Yes" to a combined question asking both
  whether `payload.elf` is kstuff and whether an FPKG/homebrew
  title launched. Because the question combined two claims, neither
  is recorded here as individually proven.
- Exact chain, source, versions and artefact hashes: unreported.
- Crash/retry history and success rate: unreported.
- FPKG install/launch result: unreported.
- Whether any Mini-PS5-built artefact was involved: unreported;
  specifically, no evidence that hash `e455ad24…c0a` ran.

## Verdict impact

None. The exact-chain verdict remains **NO-GO**: there is still no
documented retail 14.40 test of the exact reproducible hash
`e455ad24…c0a`, and hypervisor access / Linux boot remain missing
(loader support only to 13.60). This observation is consistent
with the externally porter-reported 14.40 payload environment, but
adds no independently verified chain identity.
