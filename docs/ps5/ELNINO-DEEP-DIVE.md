# ElNino Deep-Dive — What It Provides on Slim 14.40, and What Is Missing for Linux

Milestone started 2026-12-26. Documentation-only research from primary
public sources. No exploit development, deployment steps, hosting/DNS/
payload instructions, proof-of-concept code, or offsets.

Firmware posture: **preserve PS5 Slim 14.40, never update.** Mini PS4
test results (`docs/ps4/VERIFICATION-2026-12-26.md`) are not PS5
compatibility evidence.

## Verdict

**Verified:** ElNino is a real public WebKit-to-kernel chain listing
14.40 supported, tested end-to-end by its 14.40 porter on a retail
PS5 Slim [1][2]. **Experimental:** reliability, payload compatibility
and the separate kstuff/FPKG layer. **Not provided:** no hypervisor
escape, no Linux. No credible publicly documented route currently
gives hypervisor-level privilege on 14.40.

## Exactly what ElNino provides

| Layer | Capability | Status |
|---|---|---|
| Entry | WebKit `CSSSegmentedFontFace::fontRanges` use-after-free | Verified [2] |
| Native execution | WebKit corruption → repeatable native/syscall primitive | Verified [2] |
| Kernel access | Stale GPU page-table mappings → kernel read/write, credential/security-flag patching; porter verified UID/GID 0, GPU DMA write, RWX jitshm execution | Verified on porter's Slim [2] |
| Payload execution | `elfldr` → Payload Manager → unsigned ELF payloads | Verified [1][2] |
| Homebrew/FPKG | Not ElNino alone: needs separate kstuff + ShadowMount+ payloads | Verified distinction; ecosystem experimental [2][3] |

14.40 reportedly shares kernel layout with 14.23 while WebKit
offsets moved; porter measured offsets via probes on his retail Slim
(some unused calibration placeholders explicitly labelled) — stronger
than a firmware-string addition [2].

## 14.40 applicability — evidence tiers

E0 claim · E1 public code+listing · E2 developer end-to-end exact
fw/model · E3 independent replication · E4 broad quantified reliability.

| Claim | Tier | Basis |
|---|---|---|
| ElNino supports 14.40 | E3 | Merged code, porter Slim test, independent report [1][2][4] |
| Works on PS5 Slim 14.40 | E2, approaching E3 | Porter retail Slim end-to-end; independent reports don't consistently identify variant |
| Reliable on a specific Slim 1TB unit | Not E4 | No SKU/revision replication, no attempt/success denominator published; any % is speculation |
| kstuff/FPKG on 14.40 | E2–E3 experimental | ElKerninoStuff tested by porter; profiles explicit [2][3] |
| HV escape / Linux on 14.40 | E0 / unsupported | Not claimed by ElNino; loader FAQ "No" ≥14.00 [5] |

Limitations: tethered runtime state lost on reboot; no releases/tags
(moving main); probabilistic kernel-stage misses/crashes reported
across 14.xx; payload fragmentation (each payload needs 14.40
profiles); exact Slim SKU/revision of porter unit undocumented.

## Credible public routes to required (HV) privilege — assessed

- **Known HV bug (S3-resume/`startup_mp`, Byepervisor-Reborn):**
  verified ≤13.60, requires prior kernel exploit, defeats XOM [6][7].
  No 14.40 port/proof. Patch boundary **unreconciled**: 14.00 vs
  14.10 sources conflict (PSDevWiki vuln page vs serial table vs
  Byepervisor "could work on 14.00 with modifications"); all place
  14.40 beyond it [8][9].
- **kstuff-ng official:** releases 1.00–13.60, kernel/ShellCore
  patching, not HV [10]. **ElKerninoStuff fork:** experimental 14.xx
  no-TF + A53 DMA bootstrap; works around HV debug-delivery
  restriction, does not control HV/VMCB/nested paging [3]. FPKG
  working ≠ Linux close.
- **ps5-linux-loader:** selected ≤13.60, FAQ ≥14.00 "No" [5].
- **Older HV bugs:** APIC/Secure Exception (patched 8.00), HV heap
  OOB (6.50), TMR (5.00), QA-flag/jump-table (3.00) [8]. No public
  14.40 variant.
- **GPU/A53 DMA:** guest/kernel-data primitives verified/experimental;
  no 14.40 HV/VMCB access documented. Plausible research surface only.
- **DevKit/TestKit/debug settings:** no retail 14.40 shortcut found;
  same HV to defeat [11].
- **PSP fault injection / BootROM keys:** verified research, no
  packaged retail 14.40 chain; keys alone ≠ code execution.
- **Zen 2 side channels:** PS5 applicability untested/speculative [8];
  layout leaks at most, no HV write/execute primitive.
- **Private claims:** speculation until HV/VMCB control or Linux
  handoff demonstrated on 14.40 specifically.

## Missing capabilities ElNino → Linux, ranked

Present: WebKit entry, kernel R/W, payload loading, experimental
kernel/ShellCore data patching.

1. **HV boundary crossing on 14.40** — fatal blocker. HV memory/VMCB
   R/W, HV/root execution, or equivalent disabling nested paging/XOM/GMET.
2. **Full kernel-text control all cores** — R/W `.text`, AP/resume
   control beyond data-oriented no-TF workarounds.
3. **Bare-metal handoff** — quiesce GameOS+HV, SVM/IOMMU/TMR state,
   memory maps/firmware tables, all-CPU bring-up on Slim 14.40.
4. **14.40 loader port + validation** — offsets/tables, display/kernel
   handoff; upstream explicitly unsupported ≥14.00.
5. **Platform validation from 14.40 state** — GPU/display, storage,
   USB, network, BT, fan/power, suspend. ≤13.60 results don't transfer
   by assumption. Boots ≠ supported ≠ ready; readiness gates R1–R9 in
   `MISSING-CAPABILITIES.md` still apply.

## Acceptance criteria for this milestone (issue #16)

- [x] ElNino capabilities table with verified/experimental labels
- [x] 14.40 evidence tiers per claim, success rate stated unknown
- [x] HV routes assessed primary-source, patch conflict unreconciled
- [x] Missing capabilities ranked in dependency order
- [ ] Re-verify on any ElNino release/tag or new HV disclosure
- [ ] Close only when HV trigger criteria in `TRIGGER-WATCH.md` fire
      or milestone superseded — not on kstuff/FPKG progress alone

## Sources (accessed 2026-12-26)

1. https://github.com/BreadJS/elnino
2. https://sidharthify.tech/blogs/blog-25-12-26/
3. https://github.com/Fenix46/kstuff-ng-14.23/releases
4. https://github.com/BreadJS/elnino/issues/65
5. https://github.com/ps5-linux/ps5-linux-loader
6. https://github.com/PS5Dev/Byepervisor-Reborn
7. https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md
8. https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities
9. https://www.psdevwiki.com/ps5/Serial_Number_guide
10. https://github.com/EchoStretch/kstuff-ng/releases
11. https://github.com/soniciso1/ps5-linux
