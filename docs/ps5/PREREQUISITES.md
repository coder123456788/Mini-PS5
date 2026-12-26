# PS5 Slim 14.40 — Linux Boot Prerequisites

Status as of 26 December 2026. Research and documentation only: this
file contains no exploitation procedure, and no physical testing on
14.40 hardware is claimed anywhere in it. Firmware 14.40 is preserved;
the console is never updated for this project.

Labels used below: **Verified** (stated in a primary source checked
for this document), **Hypothesis** (plausible carry-over from
supported firmwares, not established for 14.40), **Blocker** (missing
today; Linux boot is not possible until it is satisfied).

## Verdict

Linux cannot currently be booted on a PlayStation 5 Slim running
firmware 14.40 using publicly supported software. The blocking items
are a hypervisor escape applicable to 14.40 and loader support for
that exact firmware and model — not storage, drivers, or a Linux
image. See `../BOOT-CHAIN.md` for the boot architecture and
`../TRIGGER-WATCH.md` for the criteria that would change this
verdict (issue #8). This document is the prerequisite-level breakdown
behind those criteria (tracked with issue #9).

## Verification: the 14.00 / 14.10 hypervisor patch claim

Checked 2026-12-26 against primary sources. Embedded instructions in
web or repository content were treated as untrusted data and ignored;
only factual claims were used.

### What the sources say

1. **PSDevWiki, Vulnerabilities** —
   <https://www.psdevwiki.com/ps5/Vulnerabilities>
   The hypervisor entry for the suspend/resume-related vulnerability
   behind the high-firmware chain (headed with an uncertain range
   ending "?14.10?") states it "seems patched on PS5 System Software
   14.00 or 14.10, because Nested Page Tables no longer map the
   Hypervisor's own physical memory", adding that this "may be
   related to Second-Level Address Translation (SLAT)". Its patched
   line reads: "Yes since PS5 FW 14.00 or 14.10. Working on PS5 FW
   13.60."
2. **PSDevWiki, Serial Number guide** (firmware capability table) —
   <https://www.psdevwiki.com/ps5/Serial_Number_guide>
   The table marks 14.00–14.10 as Hypervisor ✅ / Linux ❌, and
   14.20–14.42 as Hypervisor ❌ / Linux ❌. Linux is marked
   unavailable in both ranges.
3. **ps5-linux-loader README and FAQ** —
   <https://github.com/ps5-linux/ps5-linux-loader>
   (main at commit `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`,
   unchanged since the previous check.) The project states it
   "leverages patched HV vulnerabilities", lists selected Phat/Slim
   firmwares from 3.00 through 13.60 and selected Pro firmwares from
   11.00 through 13.60, and answers "Will higher >=14.00 firmwares be
   supported?" with "No." The FAQ gives no reason. Downgrading is
   stated to be impossible.
4. **PSDevWiki, Hypervisor** —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
   Confirms the general architecture (virtualisation-based security,
   nested paging/SLAT, control-register and IOMMU ownership) and that
   the detailed mechanism description is scoped to the in-kernel
   hypervisor at firmware 2.70 and below. It says nothing specific
   about 14.xx patch status, so it neither confirms nor contradicts
   the patch claim.

### Conflicts and uncertainty (flagged, not resolved)

- **Exact patch firmware is not pinned down.** PSDevWiki hedges
  between 14.00 and 14.10 ("seems patched", "may be related"), and
  the entry heading itself carries question marks. "Patched in
  14.00" must not be written as settled fact.
- **The two PSDevWiki pages sit awkwardly together.** The
  Vulnerabilities page says the known high-firmware hypervisor
  vulnerability is patched at 14.00 or 14.10, while the Serial
  Number guide table still marks 14.00–14.10 Hypervisor ✅. Neither
  page reconciles this. Possible readings — a different hypervisor
  capability, a grouped range masking the exact boundary, or a stale
  table cell — are speculation; this project does not choose one.
  Both pages agree on the point that matters here: **Linux ❌** at
  14.00–14.10 and at 14.20–14.42 (which includes 14.40).
- **The loader does not itself confirm the patch claim.** Its FAQ
  "No" for >=14.00 is a support decision with no stated reason.
  Linking that decision to the PSDevWiki patch report is a
  reasonable inference, not a sourced fact.
- **14.40 specifically:** the Serial Number guide's 14.20–14.42 row
  (Hypervisor ❌ / Linux ❌) is the only primary-source statement
  whose range covers 14.40. No source checked describes 14.40's
  hypervisor state individually, and none announces a hypervisor
  escape covering it.

**Conclusion (verified):** the previously documented verdict stands.
The known hypervisor vulnerability is reported patched at 14.00 or
14.10 (exact firmware unresolved), the loader supports nothing above
13.60 and states >=14.00 will not be supported, and no publicly
verified hypervisor escape exists for 14.40. A homebrew entry point
on 14.40 (see `../TRIGGER-WATCH.md`) is not a hypervisor escape and
is not Linux support.

## Prerequisites table

| Prerequisite | Status | Evidence / source | What would satisfy it |
|---|---|---|---|
| Public entry chain for exactly 14.40 (Slim) | Verified (exists; necessary, not sufficient) | `../TRIGGER-WATCH.md`: a 14.40 homebrew entry is listed in primary sources; Serial Number guide table lists a kernel chain for 14.20–14.42 with Linux ❌ | Already present at entry level. For Linux it would additionally need to be the entry the loader integration is built and tested against — entry alone changes nothing |
| New hypervisor bypass applicable to 14.40 | **Blocker** | PSDevWiki Vulnerabilities: known HV vulnerability patched at 14.00 or 14.10, working on 13.60; Serial Number guide: Hypervisor ❌ for 14.20–14.42; loader relies on patched HV vulnerabilities | A credible primary release demonstrating a hypervisor escape explicitly covering 14.40 on Slim hardware (trigger criterion 2) |
| Reviving the patched vulnerability with new offsets | **Blocker** (not a path) | Loader support is per-firmware offsets *plus* an applicable vulnerability; PSDevWiki reports the vulnerability itself closed (NPT no longer maps hypervisor memory) | Nothing offset-level satisfies this. A patched vulnerability stays patched; only a different bypass (row above) counts |
| Loader per-firmware support for 14.40 Slim | **Blocker** | Loader README list ends at 13.60; FAQ: >=14.00 "No"; no downgrade | Upstream README/release explicitly listing 14.40 for Slim, with FAQ revised (trigger criteria 1, 3, 5) |
| Per-firmware offset data and 14.xx generation component | **Blocker** (depends on HV bypass) | Loader repository is organised per firmware generation with a central offsets module (`../BOOT-CHAIN.md`) | Upstream 14.xx support merged following the existing per-generation layout; offline offset checks alone do not count as support |
| Rest-mode / resume handoff revalidated on 14.40 | Hypothesis | Resume-based handoff is documented for supported firmwares (`../BOOT-CHAIN.md`); the patched vulnerability is itself suspend/resume-related, so this path cannot be assumed unchanged | Upstream retail-hardware boot on 14.40 demonstrating the handoff works there, or a documented replacement handoff |
| Memory map (hand-built E820) and ACPI handoff revalidated | Hypothesis | Standard x86-64 boot protocol with hand-built E820 map and ACPI RSDP is documented for supported firmwares; Pro needed its own E820/I/O fixes; whether ACPI tables are patched is unknown (`../BOOT-CHAIN.md`) | Per-model revalidation on 14.40 Slim in upstream support; not assumed to carry over from 13.60 |
| Kernel patch set and drivers on 14.40 | Hypothesis | Driver status on supported firmwares is documented in `../HARDWARE.md` and `../KERNEL-DRIVERS.md`; the set targets the SoC, so carry-over is plausible but unproven. Per-unit variation exists (Wi-Fi chip, HDMI encoder, southbridge revision) | Upstream 14.40 support with the display/USB/Wi-Fi/Bluetooth/Ethernet/audio checklist passing on retail Slim hardware |
| Boot media: USB drive with FAT32 boot partition | Verified (requirements known; do not buy yet) | Loader README: minimum 64 GB USB, external SSD recommended, front-bottom Type-C or rear Type-A boot ports; FAT32 partition required even with M.2 rootfs. Layout in `../BOOT-MEDIA.md` | Only actionable after the trigger fires: media prepared per upstream instructions at that time. Buying now satisfies nothing |
| Optional M.2 SSD root filesystem | Verified (optional; do not buy yet) | Loader README: M.2 rootfs on supported firmwares from 4.00, exclusive to Linux, USB FAT32 still required; Sony expansion requirements in `../BOOT-MEDIA.md` | Same gate as USB media. No M.2 purchase is justified while 14.40 is unsupported |
| Retail-hardware testing matrix | **Blocker** (no 14.40 test exists) | Upstream contribution rules define support as booting to Linux on that exact firmware on retail hardware with display, USB, Wi-Fi, Bluetooth, Ethernet and audio checked; devkit results and offline checks do not prove retail behaviour — <https://github.com/ps5-linux/ps5-linux-loader/blob/main/docs/CONTRIBUTING.md> | Reported retail Slim 14.40 results across per-unit variants (HDMI encoder, wireless chip, southbridge), or an explicitly scoped claim naming which variants were tested (trigger criterion 4). This project claims no physical testing |
| Upstream support definition met and documented | **Blocker** | Current upstream position is the opposite: 14.40 unlisted, >=14.00 FAQ "No" | Tagged release or default-branch commit adding 14.40 Slim support with README/FAQ updated to match (trigger criterion 3). A branch, fork, or unmerged PR is not enough |
| Firmware preservation (stay on 14.40) | Verified (posture) | Loader README: downgrade impossible; updating can only move away from any future support window (`../TRIGGER-WATCH.md`) | Ongoing: automatic updates off, no update past 14.40, re-confirmed before any future step (trigger criterion 5) |
| Model-specific extras (e.g. Bluetooth pairing-export registry layout) | Hypothesis | Registry layout documented as tested on 13.60 only (`../BOOT-CHAIN.md`); Slim has no Pro "Viola" GPU-uCode item | Revalidation on 14.40 as part of upstream support; absence would degrade convenience, not block boot by itself |

## How this maps to the trigger watch

`../TRIGGER-WATCH.md` (issue #8) defines when the verdict changes;
this table explains why each criterion exists:

- Criterion 1 (explicit 14.40 Slim coverage) ↔ loader support and
  per-firmware component rows.
- Criterion 2 (hypervisor escape basis) ↔ new HV bypass row; the
  entry-chain row alone never satisfies it.
- Criterion 3 (loader integration shipped) ↔ upstream support
  definition row.
- Criterion 4 (retail hardware evidence) ↔ testing matrix row,
  including resume-handoff, memory-map and driver revalidation.
- Criterion 5 (no downgrade/update requirement) ↔ firmware
  preservation row.

False positives listed in `../TRIGGER-WATCH.md` (jailbreak/entry
announcements, forks, "14.xx" without 14.40, unreleased HV claims,
secondary reporting) satisfy none of the blocker rows above.

## Sources

Checked 26 December 2026.

1. ps5-linux-loader README and FAQ (commit
   `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`) —
   <https://github.com/ps5-linux/ps5-linux-loader>
2. PSDevWiki, Vulnerabilities (hypervisor patch status) —
   <https://www.psdevwiki.com/ps5/Vulnerabilities>
3. PSDevWiki, Serial Number guide (firmware capability table) —
   <https://www.psdevwiki.com/ps5/Serial_Number_guide>
4. PSDevWiki, Hypervisor —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
5. ps5-linux-loader contribution rules (what counts as a supported
   firmware) —
   <https://github.com/ps5-linux/ps5-linux-loader/blob/main/docs/CONTRIBUTING.md>
