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
- No evidence that Mini-PS5's reproducible kstuff hash
  `e455ad24…c0a` ran; the Mini-PS5-built artefact verified later
  that evening was the separate diagnostics payload (below).

## Verdict impact

The porter artefact `67baa701…2b4de` is now documented launching
on the owner's own retail Slim 14.40, upgrading that artefact's
evidence from external porter/author reports to an owner-console
data point. The verdict for Mini-PS5's own reproducible build is
unchanged: **NO-GO**, because there is still no documented retail
14.40 test of the exact reproducible hash `e455ad24…c0a`, and
hypervisor access / Linux boot remain missing (loader support
only to 13.60).

## Mini PS5 Diagnostics console verification (~18:57)

Later the same evening, at approximately 18:57 Europe/Bucharest,
the owner added the **Mini PS5 Payloads** custom source
(`payload-repo/payloads.json` in this repository) to Payload
Manager, installed **Mini PS5 Diagnostics v0.1.0** from it, and
launched it on the same retail PS5 Slim on firmware 14.40. The
console showed the notification:

> Debug: Mini PS5 payload: CFI-2016 B01Y, CPU 68 C

This console-verifies the project's original read-only diagnostics
payload — 111,864 bytes, SHA-256
`e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54`
— delivered through the Payload Manager custom-repository route,
with the manager's catalog checksum matching the ELF hosted at
`payload-repo/mini-ps5-payload.elf` in this repository (hash
re-verified against the catalog on recording). The payload only
queries the hardware model name and CPU temperature and shows a
notification; it writes no files and changes no settings.

Scope limits: this verifies our own userland payload and the
repository delivery route only. It is not evidence for the
reproducible kstuff hash `e455ad24…c0a`, not hypervisor access,
and not Linux progress. The NO-GO verdict for that kstuff hash is
unchanged.

## Addendum — ProsperoStore, later 2026-12-28

Owner-confirmed later the same evening (approximately
21:54-22:07 Europe/Bucharest) on the same retail PS5 Slim on
firmware 14.40:

- ProsperoStore (`PPSA99000`, darkxex) folder was already in
  place under `/data/homebrew/` with correct structure
  (`eboot.bin` at the top level) and `0777` permissions, but
  no home-screen tile appeared and the ShadowMountPlus web UI
  on port 10101 was unreachable.
- After updating/launching ShadowMountPlus (1.7beta13+ line,
  which declares firmware 14.00-14.42 support; exact build
  used not recorded), the ProsperoStore tile appeared and
  the native store opened. This is the real native store
  route the owner asked for, distinct from this project's
  own store page/tile and from the LightningMods Store app
  (`NPXS39041`), which remains untested with nexHEN.
- Through ProsperoStore the owner installed the Among Us
  Android-wrapper title `PPSA75866`. First launch failed
  with the wrapper's own "No game file" notification (the
  wrapper ships without game data). After the owner placed
  the game file in the app's `game` folder, the title
  launched on the console. Owner verdict: it works, but
  "not worth it".
- A kernel panic occurred earlier in the evening while
  loading a PS4 package; the console recovered. Cause not
  established; not attributed to any specific payload.
- Owner note: GTA 6 acquisition is delayed by roughly one
  month. Firmware posture unchanged regardless: preserve
  14.40, never update for a game.

Scope limits: this verifies ShadowMountPlus registration
and ProsperoStore install/launch of one wrapper title on
this unit/firmware, owner-confirmed. It does not verify
nexHEN, the LightningMods Store, this project's backend
download/install dispatch (still failing, see
`PKG-STORE-14.40.md`), the reproducible kstuff hash
`e455ad24…c0a`, hypervisor access, or Linux progress.
NO-GO verdict for that kstuff hash is unchanged.
