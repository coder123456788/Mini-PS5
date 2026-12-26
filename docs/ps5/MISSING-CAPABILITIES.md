# Missing Capabilities Matrix — PS5 Slim 14.40 Linux Boot

Status as of 26 December 2026. Research and documentation only: no
exploitation procedure, no exploit development or deployment, and no
physical testing on 14.40 hardware is claimed. Firmware 14.40 is
preserved; the console is never updated for this project.

This matrix ranks, in dependency order, the exact technical
capabilities missing before Linux can boot on a retail PS5 Slim on
firmware 14.40. It complements, and does not replace:

- [`PREREQUISITES.md`](PREREQUISITES.md) — prerequisite breakdown and
  verification of the 14.00/14.10 hypervisor patch claim (issue #9).
- [`JAILBREAK-RESEARCH.md`](JAILBREAK-RESEARCH.md) — public
  vulnerability/entry-point documentation and gap analysis.
- [`../ROUTES-TO-LINUX.md`](../ROUTES-TO-LINUX.md) — legitimate
  publicly documented routes and what each proves for 14.40.
- [`../BOOT-CHAIN.md`](../BOOT-CHAIN.md) — boot architecture and
  supported-firmware handoff.
- [`../TRIGGER-WATCH.md`](../TRIGGER-WATCH.md) — primary-source
  criteria that would change the verdict (issue #8), monitored by
  `tools/upstream-check/`.
- [`TESTING-MATRIX.md`](TESTING-MATRIX.md) — gated retail testing
  template; conflicting upstream claims handled under issue #12.
- [`../ROADMAP.md`](../ROADMAP.md) — milestones M0–M5; first boot
  (M4) is gated on the trigger watch.

## Labels

- **Verified** — stated in an existing project document citing a
  primary source checked for that document.
- **Inference** — reasoned conclusion from verified structure.
- **Speculation** — possible carry-over with no 14.40 evidence;
  never a substitute for a test result.
- **Blocker** — missing today; everything below it in dependency
  order is unreachable or unprovable until it is satisfied.

## Verdict

**Verified:** Linux cannot currently be booted on a retail PS5 Slim
on firmware 14.40 using publicly supported software. Public loader
support ends at 13.60, 14.00+ is explicitly unsupported upstream,
downgrading is impossible, and no publicly verified hypervisor
escape exists for 14.40. The first missing capabilities are access
capabilities — a hypervisor bypass and loader support for exactly
14.40 Slim — not storage, drivers, or a Linux image. Preparing
later rows cannot move the verdict while an earlier blocker stands,
and none justifies buying hardware or updating firmware.

## Ranked missing-capabilities matrix

| Rank | Capability | Status | Evidence | What satisfies it | Who | Gate |
|---|---|---|---|---|---|---|
| 0 | Firmware preservation: exactly 14.40, auto-updates off | Verified posture, ongoing | Downgrade impossible, support ends 13.60 | Continued preservation; no procedure may require update/downgrade | Us | Trigger criterion 5 (#8) |
| 1 | Entry chain for exactly 14.40 Slim integrated with a Linux loader | Partly present, not sufficient. 14.40 homebrew entry exists (Verified, ElNino, early/tethered); loader integration is Inference | Entry is not an HV escape and not Linux support (`TRIGGER-WATCH.md`, `JAILBREAK-RESEARCH.md`) | Upstream loader support for 14.40 Slim retail-tested against a named entry path | Upstream | Trigger 1–3 (#8) |
| 2 | New hypervisor bypass applicable to 14.40 | **Blocker. Verified absence in checked primary sources** | Known HV vuln reported patched 14.00 or 14.10 (exact fw unresolved); 14.20–14.42 HV ❌/Linux ❌; offsets cannot revive a patched vuln | Credible primary HV-escape release explicitly covering 14.40 Slim, integrated into a loader | Upstream/external only; this project does not develop/deploy exploits | Trigger 2 (#8), #9 |
| 3 | Per-firmware offsets, 14.xx component, shipped loader integration | **Blocker, depends on rank 2** | Loader list ends 13.60, FAQ ≥14.00 "No" (Verified) | Tagged release/default-branch commit adding 14.40 Slim, README/FAQ updated. Branch/fork/PR/offline offsets ≠ support | Upstream | Trigger 1,3 (#8) |
| 4 | Rest-mode/resume handoff revalidated on 14.40 | Blocker; carry-over Speculation | Resume handoff verified ≤13.60; patched vuln is resume-related, so unchanged carry-over cannot be assumed | Retail 14.40 Slim boot demonstrating handoff, or documented replacement | Upstream | Trigger 4 (#8) |
| 5 | Memory map/ACPI/bare-metal handoff revalidation | Blocker; carry-over Speculation | E820/ACPI RSDP/CPU rendezvous/IOMMU/VRAM verified ≤13.60; ACPI patching unknown; Pro needed model fixes | Per-model retail revalidation evidenced by kernel boot with recorded memory/CPU | Upstream; us record | Trigger 4 |
| 6 | Kernel patch set/config compatible with 14.40 | Inference/Speculation | Stock stable + patch/config verified ≤13.60 only | Upstream 14.40 support naming kernel artefact, booting retail Slim | Upstream | Trigger 1,3,4 |
| 7 | GPU/display on actual Slim unit | Speculation for 14.40; Verified ≤13.60 with per-unit exceptions | amdgpu/Mesa/HDMI work ≤13.60; FLAVA3 vs VERDE encoder/display variance; no loader framebuffer | Retail 14.40 results per resolution/refresh, named display/encoder or `unknown` | Upstream + us evidence | Testing-matrix display rows |
| 8 | Storage/boot media on 14.40 | Requirements Verified ≤13.60; 14.40 behaviour Speculation. Do not buy yet | USB ≥64GB, FAT32 boot always required, M.2 rootfs optional, internal SSD untouched | After trigger: media per then-current upstream instructions booting retail 14.40; never follow Sony update advice | Upstream + us (checker gate R4) | Trigger first |
| 9 | USB/Ethernet/Wi-Fi/Bluetooth/audio on actual unit | Speculation for 14.40; Verified ≤13.60 with variants | Wireless chip/southbridge/HDMI-audio variance; BT registry tested 13.60 only | Upstream support + retail checklist with variants recorded/`unknown` | Upstream + us | Support definition; matrix rows |
| 10 | Userspace/rootfs + Mini PS5 framework in it | Blocker for "ready" claim, not kernel boot. Rehearsal done on VM + Mini PS4 (#7 closed), proves nothing about 14.40 | Rehearsal artefacts labelled not-PS5 | After ranks 1–9: userspace + framework on booted 14.40 with measured data | Us | Roadmap M5, gate R7 |
| 11 | Retail-hardware verification by this project | **Blocker. No 14.40 test exists** | Upstream support = retail boot exact fw + display/USB/Wi-Fi/BT/Ethernet/audio; offline/devkit ≠ retail; matrix rows all `Not run (gated)` | Completed gated matrix, repeat boot, return-to-stock, evidence, Fail/Blocked published | Us, after trigger | Matrix G1–G7 |
| 12 | Documented upstream support definition met for 14.40 Slim | **Blocker. Current position is opposite** | 14.40 unlisted, FAQ "No"; PSDevWiki 14.00–14.10 conflict unresolved, all agree Linux ❌ >13.60 | README/release listing 14.40 Slim + FAQ revised + HV basis + retail evidence + no update/downgrade — all five trigger criteria | Upstream publish; us verify (#12 conflicts) | Trigger 1–5 (#8) |

Dependency reading: ranks 2–3 are hard external blockers; ranks
4–6 are boot-path revalidations, not paperwork; ranks 7–9 are
per-unit; ranks 10–12 decide whether "booted once somewhere" may be
called "ready here" and are not discharged by an upstream
announcement.

## Readiness gates beyond upstream support

Even if upstream adds 14.40 Slim support and the trigger fires,
this project must not claim readiness until every gate passes.
Upstream support is necessary; it is not our verification.

| Gate | Requirement | Evidence |
|---|---|---|
| R1 Trigger re-verification | All five trigger criteria in primary source day-of; exact commit/tag; `tools/upstream-check/` exit 2 is an early warning only, never proof | Commit/tag, date, README/release text; update #8 |
| R2 Firmware preservation | Console still exactly 14.40, auto-updates off, no update/downgrade required (incl. for M.2) | Console firmware + setting recorded |
| R3 Hardware-compat check | Exact unit/variants/display/ports/media identified (`unknown` where unknowable without opening); `hwcompat_check` tool output where applicable, host-measured vs documented-not-measured kept explicit | Session header + tool output |
| R4 Boot-media checker pass | Media validated with `bootmedia_check` CLI (strict) against then-current upstream layout before any boot attempt | Tool version/output kept with evidence |
| R5 Backup/rollback | No irreplaceable data at risk, test media erasable, internal SSD untouched, removable media only, stop conditions agreed | Backup confirmation, return-to-stock check |
| R6 Testing-matrix execution | Full matrix: G1–G7, boot + repeat boot, return to stock, display/USB/Wi-Fi/BT/Ethernet/audio/storage/CPU/thermals/logs, Fail/Blocked published | Completed matrix with evidence |
| R7 Userspace readiness | Rehearsal evidence exists; after real boot framework reports measured target data only | Rehearsal artefacts, then on-console report |
| R8 Claim scope/conflicts | Claim written before testing; conflicts recorded verbatim under #12, neither side edited | Pre-written scope kept with results |
| R9 Verdict update | Only after R1–R8 update trigger/prerequisites docs and un-gate M4 | Dated verdict citing primary source + matrix |

## Cross-references

- Issue **#8** trigger watch — ranks 1–5, 12; gate R1.
- Issue **#9** prerequisites — why each trigger criterion exists.
- Issue **#12** conflicting/changed upstream claims — gate R8.
- Testing matrix — rank 11, gate R6.
- Userspace rehearsal (#7, closed) — rank 10, gate R7; rehearsal
  success is not 14.40 evidence.

## Current state

26 December 2026: rank 0 holds, rank 1 present only as unintegrated
entry, ranks 2–3 hard external blockers, ranks 4–9 unvalidated for
14.40, ranks 10–12 incomplete by our own evidence rules. No gate
R1–R9 can pass while the trigger has not fired. Nothing here
authorises a boot attempt, firmware update, exploit step, or
hardware purchase.
