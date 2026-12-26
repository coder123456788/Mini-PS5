# Retail Testing Matrix — Template (Gated, Not Scheduled)

Status as of 26 December 2026. Tracked with issue #13; gated by the
trigger watch in [`../TRIGGER-WATCH.md`](../TRIGGER-WATCH.md)
(issue #8) and the prerequisites in
[`PREREQUISITES.md`](PREREQUISITES.md) (issue #9). Conflicting or
changed upstream claims are handled under issue #12, not by editing
results after the fact.

> **This is an empty template, not a test plan in motion.**
> No row in this document has been run. No physical testing on
> firmware 14.40 is claimed, none is scheduled, and nothing here
> authorises a boot attempt. The matrix may only be used if and
> when every trigger criterion in `../TRIGGER-WATCH.md` is verified
> in primary sources on the day. Until then every result cell stays
> `Not run (gated)`.

This document contains no exploitation procedure. If the gate ever
opens, preparation and boot follow the upstream project's own
published instructions for the exact supported firmware at that
time; those instructions are not reproduced or paraphrased here.

## Why this template exists

Upstream defines a supported firmware by retail-hardware behaviour,
not by offline checks: booting to Linux on that exact firmware on
retail hardware, with display, USB, Wi-Fi, Bluetooth, Ethernet and
audio checked (ps5-linux-loader contribution rules,
<https://github.com/ps5-linux/ps5-linux-loader/blob/main/docs/CONTRIBUTING.md>).
`PREREQUISITES.md` records that no such 14.40 result exists. This
template fixes, in advance, what evidence would count — so that a
future result cannot be graded against criteria invented after the
fact, and so that a partial result is reported as partial.

## Labels

- **Verified** — stated in a primary source checked for this
  document, or (in a future completed copy) directly observed and
  backed by the evidence named in the row.
- **Hypothesis** — plausible carry-over from supported firmwares
  (see [`../HARDWARE.md`](../HARDWARE.md)); not established for
  14.40 and never a substitute for a result.
- **Not run (gated)** — the only permitted result value today.

A row may be marked **Pass** only with evidence attached or linked
(log excerpt, photo/video of the display, command output) that a
reader can re-check. "Worked for me" without evidence is recorded
as **Unverified claim**, not Pass. **Fail** and **Blocked** are
valid, reportable outcomes and must not be deleted or reworded into
passes. **N/A** requires a stated reason (for example, a check that
does not apply to that model), not convenience.

## Safety gates — all must hold before any row is run

These gates are checked, in order, on the day of any future test.
Failure of any gate stops the session; the matrix stays gated.

| # | Gate | Requirement | Evidence to record |
|---|---|---|---|
| G1 | Trigger fired | All five criteria in `../TRIGGER-WATCH.md` verified in the upstream primary source that day: explicit 14.40 Slim coverage, hypervisor-escape basis, shipped loader integration, retail-hardware evidence, no downgrade/update requirement | Upstream commit/tag, date checked, link to the exact README/release text |
| G2 | Firmware preserved | Target console is still on firmware 14.40, automatic updates are off, and nothing in the procedure requires updating past 14.40 or downgrading. Firmware is never updated for this project | Firmware version as shown by the console, recorded before the session; automatic-update setting confirmed off |
| G3 | Internal SSD untouched | The internal SSD is not written to, repartitioned, or used as Linux storage. Linux storage, if any, is removable media only, per upstream instructions. This matches the supported-firmware behaviour recorded in `../HARDWARE.md` (Verified for supported firmwares; Hypothesis for 14.40 until observed) | Storage layout before/after; confirmation that console OS still boots normally afterwards |
| G4 | Reversible media only | All boot/root media is removable and can be disconnected to return the console to its prior state. No permanent modification, no opened console, no soldering, no devkit-only tooling | Media description; post-test return-to-stock check (console OS boot, firmware still 14.40) |
| G5 | Data safety | No irreplaceable data depends on the test console or the test media; anything needed is backed up elsewhere first. Test media is treated as erasable | Backup confirmation recorded before the session |
| G6 | Scope honesty | The claim that will be made afterwards is written down before testing (which model, which firmware, which variants), so results cannot be silently widened later | Pre-written claim scope, kept with the results |
| G7 | Stop conditions | Stop and record **Blocked** on: any prompt to update firmware, any step not in the upstream instructions for that exact firmware, unexpected writes to internal storage, overheating/abnormal fan behaviour, or loss of the ability to return to console OS | Reason for stopping, verbatim where possible |

## Coverage axes

A single unit passing does not generalise. Results are reported per
combination actually tested, and untested combinations stay
`Not run (gated)` — they are never inferred from a neighbouring row.

### Models

| Model | Notes for the matrix |
|---|---|
| Phat | Original model. Separate row set; a Phat result says nothing about Slim or Pro |
| Slim | The target model for this project (firmware 14.40). The only model whose result can satisfy this project's trigger criterion 4 |
| Pro | Separate row set. Pro has model-specific items on supported firmwares (for example its own memory-map fixes, per `PREREQUISITES.md`); a Pro result says nothing about Slim |

### Firmware

- Each firmware is its own row set. Support or a pass at one
  firmware (for example 13.60, or a neighbouring 14.xx version)
  is **not** evidence for 14.40.
- Record the exact firmware string as reported by the console and
  by the upstream support list; "14.xx" is not an acceptable value.
- If upstream support ever lands for a different firmware only,
  that is a separate decision for the console owner (trigger
  criterion 5), not a reason to update and not a matrix result.

### Per-unit variants (record for every unit tested)

Driver behaviour on supported firmwares varies by unit
(`../HARDWARE.md`, Verified for supported firmwares; Hypothesis
that the same axes matter on 14.40):

- HDMI encoder variant (affects 120 Hz/HDR and some-monitor
  failures on supported firmwares)
- Wireless chip variant (Slim units ship with more than one
  Wi-Fi/Bluetooth part, with different drivers)
- Southbridge revision
- Disc vs digital edition; internal storage size
- Display used (make/model, resolution/refresh negotiated) —
  several supported-firmware failures are display-specific, so a
  pass on one display does not clear another

Where a variant cannot be determined without opening the console,
record `unknown` rather than opening it (gate G4). A claim covering
"all Slim units" requires either results across the known variants
or an explicit scope limit naming the variants actually tested.

## Test rows

One copy of this table per model + firmware + unit. Result values:
`Pass` / `Fail` / `Blocked` / `N/A (reason)` / `Not run (gated)`.
Every row needs evidence or an explicit "no evidence captured"
note; a Pass without evidence is downgraded to Unverified claim.

### Session header (complete before any row)

| Field | Value |
|---|---|
| Date / tester | |
| Model (Phat / Slim / Pro), edition, storage size | |
| Exact firmware (as shown by console) | |
| Automatic updates confirmed off (G2) | |
| Upstream artefact tested (commit/tag, link) | |
| Trigger verification (G1) — date and source | |
| Per-unit variants (HDMI encoder / wireless chip / southbridge, or `unknown`) | |
| Display used | |
| Boot/root media (removable only, G4) | |
| Pre-written claim scope (G6) | |

### Checks

| # | Area | Check | Expected if working (basis) | Result | Evidence |
|---|---|---|---|---|---|
| 1 | Boot | Boots to a Linux login/desktop on retail hardware at the exact firmware, following upstream instructions | Upstream support definition (Verified as the criterion; outcome on 14.40 is Hypothesis until run) | Not run (gated) | |
| 2 | Boot | Repeat boot: second cold boot reaches the same state | Repeatability; a single boot is an anecdote (Hypothesis) | Not run (gated) | |
| 3 | Return to stock | After removing test media, console OS boots normally and firmware is still 14.40 | Gates G3/G4 reversibility (Hypothesis for 14.40) | Not run (gated) | |
| 4 | Display | HDMI output at 1080p/60 | Working on supported firmwares (`../HARDWARE.md`, Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 5 | Display | HDMI output at 1440p and 4K/60, each recorded separately | Broadly working on supported firmwares; some monitors black-screen (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 6 | Display | 120 Hz and HDR, where display and encoder variant allow | Encoder/display-dependent on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 7 | Display | GPU acceleration present (not software rendering); desktop/compositor usable | `amdgpu` + Mesa on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 8 | USB | Keyboard/mouse on rear Type-A ports | Working on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 9 | USB | Device on front Type-C ports (both, recorded separately) | Working on supported firmwares; boot ports are front-bottom Type-C / rear Type-A (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 10 | USB | USB storage device mounts and reads/writes | Working on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 11 | Wi-Fi | Networks scan; connects; sustained transfer; record wireless chip variant and driver | Working on supported firmwares, driver depends on chip variant (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 12 | Bluetooth | Adapter present; pairs with a controller; input works; survives reboot or re-pairing need is recorded | Working on supported firmwares (Verified there; Hypothesis for 14.40). Pairing-export registry layout is documented as tested on 13.60 only (`PREREQUISITES.md`) | Not run (gated) | |
| 13 | Ethernet | Link up at gigabit; sustained transfer | Working on supported firmwares via custom driver (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 14 | Audio | HDMI audio output on the test display | Working with exceptions on supported firmwares — fails on some monitors (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 15 | Audio | Controller/headset audio path, if used | Not established even as a supported-firmware claim in `../HARDWARE.md`; record observation only (Hypothesis) | Not run (gated) | |
| 16 | Storage | Root filesystem on removable USB media: boots, persists across reboot | USB FAT32 boot partition required on supported firmwares (`../BOOT-MEDIA.md`; Verified there, Hypothesis for 14.40) | Not run (gated) | |
| 17 | Storage | Optional M.2 root filesystem, only if upstream 14.40 support explicitly includes it and gate G3 still holds | Optional on supported firmwares from 4.00, USB FAT32 still required (Verified there; Hypothesis for 14.40). Do not buy media for this row while gated | Not run (gated) | |
| 18 | Storage | Internal SSD untouched: console OS, games and saves intact after the session | Gate G3; Linux does not write to internal SSD on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 19 | CPU/memory | All 8 cores / 16 threads visible; usable memory recorded; boost behaviour noted | ~14 GB usable, boost via driver/tool on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 20 | Thermals/fan | Fan control present; no abnormal temperatures or shutdown under sustained load | Fan/boost control working on supported firmwares (Verified there; Hypothesis for 14.40) | Not run (gated) | |
| 21 | Optical (disc models) | Blu-ray drive readable, where fitted | Working on supported firmwares (Verified there; Hypothesis for 14.40). `N/A (digital edition)` where not fitted | Not run (gated) | |
| 22 | Sleep/resume | Record behaviour only; **not** a pass criterion | Not supported on supported firmwares — no resume from rest mode (Verified there). A failure here does not fail the matrix; a success would be new information | Not run (gated) | |
| 23 | Stability | Sustained session (duration recorded) without crash, freeze, or display loss | No upstream duration is defined; record the duration actually run (Hypothesis) | Not run (gated) | |
| 24 | Logs | Boot and kernel logs captured and attached for the session, including for failed rows | Evidence rule above; failures without logs are still recorded as Fail/Blocked | Not run (gated) | |

## Reporting rules

- Report the exact combination tested: model, edition, exact
  firmware, per-unit variants (or `unknown`), display, upstream
  commit/tag. Never widen a result to another model, firmware,
  variant, or display.
- Publish Fail and Blocked rows alongside passes. A matrix with
  only passes and no logs is treated as an unverified claim.
- If upstream claims and observed results conflict, record both
  verbatim with dates and sources under issue #12; do not edit
  either to match the other.
- A completed Slim 14.40 matrix would satisfy the evidence side of
  trigger criterion 4 for the variants tested. It does not by
  itself fire the trigger: criteria 1–3 and 5 must also hold in
  primary sources (`../TRIGGER-WATCH.md`).
- Homebrew/jailbreak results on 14.40 are not matrix rows. An entry
  point that runs payloads inside the console OS is not a Linux
  boot and must not be recorded as one (false-positive rules in
  `../TRIGGER-WATCH.md`).

## Current state

As of 26 December 2026 the trigger has not fired: public loader
support ends at firmware 13.60, firmware 14.00 and higher is
explicitly unsupported upstream, the known hypervisor vulnerability
is reported patched at 14.00 or 14.10 (exact firmware unresolved),
and the PSDevWiki serial guide marks 14.20–14.42 — the range
covering 14.40 — as Hypervisor ❌ / Linux ❌. See
[`PREREQUISITES.md`](PREREQUISITES.md) for the sourced breakdown.
Every row above therefore remains `Not run (gated)`, and no test
session is scheduled.

## Sources

Checked 26 December 2026. Primary sources only.

1. ps5-linux-loader README and FAQ (supported firmwares, >=14.00
   position, boot media) —
   <https://github.com/ps5-linux/ps5-linux-loader>
2. ps5-linux-loader contribution rules (retail-hardware support
   definition and checklist) —
   <https://github.com/ps5-linux/ps5-linux-loader/blob/main/docs/CONTRIBUTING.md>
3. PSDevWiki, Vulnerabilities (hypervisor patch status) —
   <https://www.psdevwiki.com/ps5/Vulnerabilities>
4. PSDevWiki, Serial Number guide (firmware capability table) —
   <https://www.psdevwiki.com/ps5/Serial_Number_guide>
5. Project documents: [`PREREQUISITES.md`](PREREQUISITES.md),
   [`../TRIGGER-WATCH.md`](../TRIGGER-WATCH.md),
   [`../HARDWARE.md`](../HARDWARE.md),
   [`../BOOT-MEDIA.md`](../BOOT-MEDIA.md) (driver/media status on
   supported firmwares; Hypothesis for 14.40 throughout).
