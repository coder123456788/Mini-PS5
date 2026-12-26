# Architecture gaps — PS5 Slim 14.40

Date 2026-12-26, head 6deb8dd. Parked tracks stay parked. No vulnerability
claimed; unverified != weak.

## Trust-boundary map (evidence grade)
Userland SELF/XOM -> guest kernel: kernel data R/W + payload on Slim
14.40 porter-verified (ElNino). Guest kernel -> HV: NPT/GMET/xotext,
CR/MSR intercepts documented in detail only <=2.70; 14.xx evidence is
behavioural fragments (root0 unmapped 14.10, #DB withheld 14.xx).
HV -> PSP/Secure Loader: <=2.70 dump path only. Loader/Linux <=13.60.
Model risk: it draws one continuous HV across 2.70->14.40; every
documented change (3.00 separate HV, 8.00 APIC patch, 14.10 root0,
14.xx #DB) proves the real HV drifted while the map did not.

## Gap 1 — 14.40 HV build identity / continuity
Unknown: which HV build runs on Slim 14.40, and how much <=2.70 design
survives. No public HV binary, hash, version string or measurement.
Why: every boundary claim inherits this assumption; if continuity is
wrong, parked-track conclusions and the data-only ceiling need regrading.
Evidence needed: primary HV version/measurement disclosure per firmware.
Public? No. Safe investigation: provenance census of public trees —
classify each 14.xx claim measured-on-14.40 vs profile-assumed vs
<=2.70-extrapolated (reuse corpus indexer categories). Confidence: high
that identity is undocumented.

## Gap 2 — What enforces the data-only ceiling on 14.40
Unknown: exact mechanism/granularity keeping kernel .text XOM and NPT
HV-owned on 14.40 (xotext/GMET documented <=2.70 only; no 14.xx NPT
dump, no per-page evidence). Why: this is the kernel->HV boundary
itself; model treats it as one wall, hardware may enforce several
independent mechanisms with different firmware histories.
Evidence needed: 14.xx NPT/xotext primary disclosure or measured
fault behaviour report. Public? No. Safe investigation: dated claim
census for xotext/GMET/NPT by firmware, count 14.xx-measured rows;
expect near zero — that count is the result. Confidence: high ceiling
holds (no contrary 14.40 evidence), low on mechanism.

## Gap 3 — Kernel-writable shared state HV reads (post-3.00)
Unknown: shared QA flags/jump tables patched at 3.00; 14.xx shared-area
structures exist in public kstuff trees, but which fields HV trusts,
validates or merely observes is undocumented. Why: shared state is a
trust-direction question independent of parked hypercall/APIC/resume
tracks. Evidence needed: field-level primary documentation or HV-side
consumer disclosure. Public? Partially — guest-side structures only.
Safe investigation: static field census of shared-area definitions
across public trees by firmware, marking guest-written vs HV-written
where source shows it; unknowns stay unknown. Confidence: medium
structures exist 14.xx, low on HV trust semantics.

## Missing artifacts
14.40 HV binary/hash/version; 14.xx NPT or MSRPM dump; HV-side handler
or shared-state consumer code; measured-on-14.40 (not profile-assumed)
behaviour reports for any boundary mechanism.

## Next action
Gap 1 provenance census using existing corpus tooling categories,
one pass, report measured/assumed/extrapolated counts for 14.40 claims.

## Stopping criteria
Stop a gap when: primary disclosure resolves it (regrade model), or
two censuses each add <5% materially new rows (park, watch only), or
resolution would need console probing/exploit work (out of scope).
