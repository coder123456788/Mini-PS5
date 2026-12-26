# Evidence-driven investigation — PS5 Slim 14.40

Date 2026-12-26, head 2434d3d. Research only, no exploit/PoC, no console
experiments, firmware preserved. PS4 results do not transfer.

## Verdict
No public path kernel-data/payload -> HV/Linux on 14.40. Model is not
proof no vulnerability exists; undisclosed bugs unknowable, no probability.

## Ranking
1. Direction 2 patch/resume forensics — best evidence quality + uncertainty
reduction: known class decomposed, fix scope bounded.
2. Direction 1 kernel->HV inventory — small documented surface, mostly
<=2.70 detail, 14.40 extrapolation exposed.
3. Direction 3 DMA/PSP — kill criterion met: per-device IOMMU matrix
majority undocumented, park pending disclosure.

## 1 Kernel->HV interface
Documented: 17 hypercalls 0x0-0x10 (2 message,2 SELF,2 CPUID,7 IOMMU,
1 TMR,VMCLOSURE/STARTUP_MP/DISABLE_STARTUP_MP), names only, validation
undocumented. Intercepts CR0/CR4/MSR/EFER/CPUID/RDPRU/GMET/XOM/NPT
detailed <=2.70. Shared QA flags/jump tables <=2.70 patched 3.00;
NPT/VMCB not shared. Researcher: 14.xx HV no kernel #DB (kstuff-ng,
14.10 context, not 14.40 measurement) proves intercept surface changed.
Hypothesis/convenience: same 17 on 14.40, filter lists verbatim,
validation complete, fix class-wide.
Unknown 14.40: completeness, validation, MMIO, message/IOMMU semantics.
Safe next: catalogue-as-data >=95% citation-pinned + wiki archaeology.
Kill: two sweeps <5% new -> park.
Sources: https://www.psdevwiki.com/ps5/index.php?title=Hypervisor ;
https://www.psdevwiki.com/ps5/XOM ; https://github.com/EchoStretch/kstuff-ng ;
https://github.com/PS5Dev/Byepervisor-Reborn ;
https://github.com/ps5-linux/ps5-linux-loader

## 2 Patch/resume forensics
Documented/researcher: S3 resume reopened AP window, per-vcore NPT
selector reset root0, lazy BSP promotion, STARTUP_MP callable resume gap.
Demonstrated <=13.60, 14.00 in-principle only. Named 14.10 fix root0
unmaps HV memory, medium-high, primary deleted, contradictions unresolved.
Fix items bitmap/phase-binding/RIP-CR3/lazy-promotion post-fix status
undocumented; exploit-fails cannot distinguish point vs class. #DB change
not fix evidence.
Unknown: fix scope cores/transitions/models, sibling transitions.
Safe next: commit/wiki revision archaeology pinning rows to citations.
Kill: <5% new two sweeps, primary fix-scope statement, or any console
probing needed -> park/stop.
Sources: https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md ;
https://github.com/PS5Dev/Byepervisor-Reborn ;
https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities

## 3 DMA/PSP audit
Kill met, park. Corrections: GPU DMA .data write (unpatched as of 12.00,
14.40 not stated, cannot .text) distinct stale GPU PTE data R/W
(13.60-14.42 wiki, porter Slim 14.40). Stale-PTE not shown IOMMU failure;
universal IOMMU mediation unproven, coverage possibly narrow (M.2).
pAMDora same SoC salvage board but primary disclaims console transfer,
fails attacker/interface/scope criteria. PSP documented HV->PSP dump
<=2.70 only; Secure Loader mailbox to kernel genuine unknown, not Linux
prerequisite nor alternate entry.
Safe next: corpus correction + watch triggers, docs only.
Sources: https://www.psdevwiki.com/ps5/index.php?title=Hypervisor ;
https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities

## Assumptions
Confirmed: NPT authority/data-only ceiling, known resume class closed
pre-14.40 all readings, loader <=13.60, intercept changed 14.xx.
Weakened: universal IOMMU mediation, GPU primitives conflated,
<=2.70 extrapolation, profile=compatibility.
Unresolved: hypercall validation/completeness, fix class-width,
per-device IOMMU, PSP mailbox commands, undisclosed bugs.

Evidence matrix: tools/baseline/evidence-matrix.json validated by
tools/baseline/validate_evidence.py.
