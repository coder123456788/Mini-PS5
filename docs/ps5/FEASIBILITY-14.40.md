# Feasibility Report — PS5 Slim 14.40 Privilege and Linux Boot

Date: 2026-12-26. Research/documentation only. No exploit
development, deployment steps, hosting/DNS/payload instructions, or
proof-of-concept code. Firmware **14.40 preserved, never updated.**
Mini PS4 functionality and test results are unchanged and are not
PS5 compatibility evidence.

## Verdict

**Jailbreak (entry + kernel data access + payloads): feasible and
publicly demonstrated on retail Slim 14.40, experimental.**
**Linux boot: not feasible with any publicly documented capability
as of 2026-12-26.** The chain breaks at hypervisor access. No known
public research establishes a viable route to the missing HV
privilege on 14.40; a future route would require a new, currently
undisclosed HV vulnerability (speculation, not a known route).

Confidence: **high** that nothing public gives HV privilege on
14.40; **medium** on the exact firmware (14.00 vs 14.10 vs 14.20
reporting) that closed the last known HV bug — sources conflict,
unreconciled below. All sources agree HV is unavailable on 14.20+,
therefore on 14.40.

## 1. ElNino independently verified (primary sources)

Upstream lists 14.00, 14.10, 14.20, 14.22, 14.23, 14.40, 14.42 as
supported, crediting the 14.40/14.42 porter [1]. Listing ≠ equal
maturity:

- **14.40 retail Slim — strongest evidence (E2, approaching E3).**
  Porter measured offsets via probes on his own retail Slim (kernel
  layout shared with 14.23, WebKit layout moved), reported complete
  run: uid/gid 0, patched `security_flags`, GPU DMA write verified,
  jitshm RWX execution, `elfldr` + Payload Manager, photo [2].
  Independent issue report "it's working" on 14.40, model unstated [3].
- **14.42 weaker:** porter did not test it; intermittent entry
  failures reported upstream [4][5]. Similar intermittency on other
  listed firmwares — "supported" means a public profile exists, not
  first-try stability or a known success rate. **Success rate on
  14.40 Slim: unknown, no denominator published.**
- No releases/tags (moving main), tethered runtime state, no
  persistence claim.

## 2. Privilege matrix — available vs not

| Privilege | Available 14.40? | Evidence |
|---|---|---|
| WebKit native execution / syscall primitive | Yes | UAF chain described by porter [2] |
| Kernel **data** read/write | Yes | GPU stale page-table aliasing → reusable kernel R/W [2] |
| Process credential / security-flag patching | Yes | uid/gid 0 verified on porter's Slim [2] |
| Unsigned ELF payload execution | Yes | elfldr → Payload Manager [1][2] |
| FPKG/homebrew signature bypass | Separate, experimental | Not ElNino: community kstuff + ShadowMount+; porter tested on Slim 14.40, PS4 fPKGs untested by him [2][6] |
| Arbitrary ring-0 kernel code execution | **Not claimed** | Writes target data/credentials/page tables, not kernel instructions |
| Kernel `.text` plaintext read / write (XOM defeat) | **No** | No primary claim; XOM still enforced |
| Hypervisor memory/VMCB access, HV code execution | **No** | Not claimed by ElNino/kstuff; HV still enforcing (see §3) |
| Bare-metal control (SVM/IOMMU/NPT off) | **No** | Requires HV compromise |
| Linux boot | **No** | Loader ≤13.60, FAQ "No" ≥14.00 [7] |

Key distinction: kernel **data** R/W ≠ kernel-text control ≠ HV
access. Without HV bypass, public research limits attackers to
data-only kernel/usermode attacks; HV execution is what permits
dumping/modifying kernel `.text` and disabling protections [8].

## 3. Public HV research relevant to 14.40

**Last known HV bug (≤13.60):** Byepervisor-Reborn class —
TOCTOU/missing checks in suspend/resume via `STARTUP_MP`; secondary
cores brought up under insecure NPT mapping HV physical memory
incl. VMCBs, enabling HV R/W and disabling nested paging/XOM.
Requires prior kernel exploit. Supported 6.xx–13.60 [8][9].

**Patch boundary — conflict unreconciled:**
- PSDevWiki Vulnerabilities: "seems patched on 14.00 or 14.10,
  because NPT no longer map HV's own physical memory" [8].
- PSDevWiki Exploit Chains: Byepervisor "NA on 14.00+" [10].
- PSDevWiki Serial guide: HV ✅/Linux ❌ 14.00–14.10, HV ❌/Linux ❌
  14.20–14.42 [11].
- Secondary reporting credits 14.20 with patching an HV flaw
  (bounty coverage), ranges do not reconcile; no Sony advisory.
- ps5-linux-loader: patched HV vulns, 3.00–13.60, FAQ ≥14.00 "No" [7].

*Theory (labelled):* 14.00–14.10 "HV ✅" may be a private/unreleased
claim distinct from Byepervisor-Reborn, or a stale table. No primary
source distinguishes these. **14.40 is beyond every version of the
boundary.**

**Older HV bugs, all patched far below 14.40:** APIC/Secure
Exception ≤7.61→8.00; HV heap OOB ≤6.02→6.50; TMR ≤4.51→5.00;
QA-flag/in-kernel HV ≤2.70→3.00 [8]. No public 14.40 variant.

**Assessed routes to HV privilege on 14.40 — none viable publicly:**
- **kstuff (official/community):** kernel/ShellCore patching, A53
  DMA bootstrap; 14.xx no-TF workaround exists *because* HV does not
  return kernel `#DB` on 14.xx — evidence HV still enforces [6].
  FPKG working ≠ HV progress.
- **GPU/A53 DMA:** kernel `.data` writes despite HV; explicitly
  cannot write `.text` (XOM); historically only triggered separate
  HV bugs, that entry maybe patched since 10.60 [8].
- **AMD PSP:** documented direction is HV → PSP dump, not PSP → HV
  entry; generic Zen 2 PSP research has no PS5 14.40 PoC [8].
  *Theory only.*
- **Zen 2 side channels:** Inception/Zenbleed/Retbleed untested on
  PS5, possibly mitigated ~8.00/5.10; layout disclosure at most,
  no HV write/execute primitive [8]. *Theory only.*
- **DevKit/TestKit:** debug privilege is kit configuration, does
  not transfer to retail Slim; no devkit-derived 14.40 HV bypass
  public. *Inference labelled.*

## 4. Dependency map: HV → kernel-text → handoff → loader → Linux

| Link | Slim 14.40 | Satisfied by |
|---|---|---|
| 0. Entry/homebrew | Partly (ElNino, experimental, unintegrated) | Loader-integrated, retail-tested entry |
| 1. **HV access/escape** | **Missing — hard blocker** | Primary HV-escape release explicitly covering 14.40 Slim, loader-integrated. New offsets cannot revive patched vuln |
| 2. Kernel-text control | Missing, depends on 1 | Demonstrated HV-level defeat/replacement of XOM/NPT/GMET/IOMMU protections in integrated loader. *Inference:* distinct stage inferred from HV protections; docs don't list it as separate verified loader stage. Detailed HV mechanism docs are ≤2.70 design — do not assume identical on 14.40 |
| 3. Resume → bare-metal handoff | Design exists ≤13.60; missing/unvalidated 14.40 | Retail 14.40 demo of resume handoff or replacement; revalidate E820, ACPI RSDP, 16-thread rendezvous, IOMMU-off, VRAM carveout per model. Patched vuln is resume-related, carry-over is speculation |
| 4. ps5-linux-loader support | Missing (no 14.xx component/offsets/listing) | Upstream release adding 14.40 Slim + entry integration + README/FAQ reversal + retail test (display/USB/Wi-Fi/BT/Ethernet/audio). Fork/PR/offline offsets ≠ support |
| 5. Linux boot | Missing | Links 1–4 + named kernel artefact + recorded retail boot/hardware matrix. Upstream support alone ≠ our readiness (gates R1–R9, `MISSING-CAPABILITIES.md`) |

Supported-firmware handoff for reference: loader stages state →
rest mode → wake resumes into custom bootloader → standard x86-64
boot protocol (`boot_params`, hand-built E820, PS5 subarch marker,
cmdline/ramdisk, ACPI RSDP) → 64-bit kernel entry. Boot partition:
kernel, initramfs, `cmdline.txt`, `vram.txt` on FAT32 USB even with
M.2 rootfs. None of this is reachable on 14.40 today.

## 5. Unresolved questions

1. Exact patch firmware for Byepervisor class (14.00/14.10/14.20
   reporting) and whether 14.00–14.10 HV ✅ was ever real.
2. ElNino 14.40 Slim success rate, failure stage distribution,
   SKU/revision coverage beyond porter's unit.
3. FPKG completeness/stability on 14.40 (PS4 fPKGs, rest mode,
   retail side effects) — days-old stack.
4. Exact limits of kernel data R/W primitive; whether payloads can
   broaden kernel control without HV bug (no public evidence).
5. Whether any private HV research targets 14.xx — unknowable;
   speculation until HV/VMCB control or Linux handoff shown on
   14.40 specifically.
6. Per-unit Slim variation (HDMI encoder, wireless, southbridge)
   relevant only after link 1 exists.

## 6. Acceptance criteria (issue #16, next milestone)

- [x] ElNino verified primary-source, fw/model evidence tiers
- [x] Privilege matrix available vs not, data-R/W ≠ text ≠ HV
- [x] HV research + patch conflict documented unreconciled
- [x] Viable-route question answered: none public for 14.40
- [x] Dependency map HV→text→handoff→loader→Linux with satisfiers
- [ ] Re-verify on ElNino release/tag, kstuff profile change, or
      any HV disclosure claiming 14.xx
- [ ] Escalate only if trigger criteria (`../TRIGGER-WATCH.md`)
      fire: primary HV escape explicitly 14.40 Slim + loader
      integration. kstuff/FPKG progress alone does not escalate
- [ ] Close milestone when superseded by trigger event or new
      primary evidence changes a verdict row above

## Sources (accessed 2026-12-26)

1. https://github.com/BreadJS/elnino
2. https://sidharthify.tech/blogs/blog-25-12-26/
3. https://github.com/BreadJS/elnino/issues/65
4. https://github.com/BreadJS/elnino/issues/42
5. https://github.com/BreadJS/elnino/issues/61
6. https://github.com/Fenix46/kstuff-ng-14.23/releases
7. https://github.com/ps5-linux/ps5-linux-loader
8. https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities
9. https://github.com/PS5Dev/Byepervisor-Reborn
10. https://www.psdevwiki.com/ps5/Exploit_Chains
11. https://www.psdevwiki.com/ps5/Serial_Number_guide
