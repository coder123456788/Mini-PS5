# PS5 Slim 14.40 Owner Retail Observation — 2026-12-28

Owner-reported retail-console observation recorded 2026-12-28,
approximately 18:02–18:07 Europe/Bucharest.

## Scope — read this first

This is the project's first owner retail data point on the target
console. It records only what was shown and confirmed. The kstuff
artefact identity was resolved the same evening (see below): the
file the owner reports launching on the console hash-matches the
previously recorded ReSo72 porter artefact exactly. This does
**not** identify the entry chain's source or version, does **not**
prove that Mini-PS5's reproducible kstuff build
(sha256 `e455ad24…c0a`) was tested, and does **not** change the
NO-GO verdict for a defensible exact-chain 14.40 compatibility
claim for that hash (see `READINESS-VERIFICATION-14.40.md`). It is
not hypervisor-access evidence and not Linux boot progress.
Firmware posture unchanged: preserve 14.40, never update.

The artefact itself is not vendored in this repository (no licence
file in the porter repository); only its size and hash are
recorded.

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
- Artefact identity (resolved later the same evening): the owner
  supplied the `kstuff.elf` reported as launching on the console.
  Hashed locally on receipt: **2,032,824 bytes**, SHA-256
  `67baa70188b0949ea905c0090f4bc9f72e9baf39eae5c90e3e3fc8d4f272b4de`.
  That is an exact match to the ReSo72 porter artefact previously
  recorded in `PORTER-PROVENANCE-14.40.md`. The `payload.elf`
  process identity is therefore resolved: the porter kstuff
  artefact, hash `67baa701…2b4de`, launching/running on the
  owner's retail Slim on 14.40, per owner report plus the
  uploaded-file hash match.
- At approximately 18:10 Europe/Bucharest a console notification
  was shown reading "Debug: FPKG patch installed successfully."
  That establishes the FPKG patch installed on the owner's Slim
  14.40. It does not by itself establish that any FPKG game or
  homebrew title was installed or launched.

## Ambiguous / not established

- The owner earlier answered "Yes" to a combined question asking
  both whether `payload.elf` is kstuff and whether an
  FPKG/homebrew title launched. The kstuff half is now resolved by
  the hash match above; the FPKG/homebrew-launch half remains not
  individually proven.
- Entry chain source and version: unreported.
- Crash/retry history and success rate: unreported.
- FPKG title install/launch result: unreported (the FPKG patch
  itself is documented installed by the notification above; no
  title install or launch is established).
- No Mini-PS5-built artefact was involved in this observation;
  specifically, no evidence that hash `e455ad24…c0a` ran.

## Verdict impact

The porter artefact `67baa701…2b4de` is now documented launching
on the owner's own retail Slim 14.40, upgrading that artefact's
evidence from external porter/author reports to an owner-console
data point. The verdict for Mini-PS5's own reproducible build is
unchanged: **NO-GO**, because there is still no documented retail
14.40 test of the exact reproducible hash `e455ad24…c0a`, and
hypervisor access / Linux boot remain missing (loader support
only to 13.60).
