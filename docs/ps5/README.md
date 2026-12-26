# PS5 Track — Documentation Index

Long-term research toward booting Linux on a PlayStation 5 Slim on
firmware **14.40**. Firmware is never updated. Research and
documentation only: no exploitation procedure, and no physical
testing on 14.40 hardware is claimed.

Current verdict: **blocked.** Public loader support ends at firmware
13.60, firmware 14.00 and higher is explicitly unsupported upstream,
and no publicly verified hypervisor escape exists for 14.40. A
homebrew entry point alone does not change this.

This is the PS5 track. The PS4 track is documented separately in
[`../ps4/`](../ps4/); findings, firmware verdicts and boot methods do
not transfer between tracks.

## Documents

- [PREREQUISITES.md](PREREQUISITES.md) — missing access and
  prerequisites for Linux boot on 14.40 Slim, including verification
  of the 14.00/14.10 hypervisor patch claim, each labelled
  verified / hypothesis / blocker.
- [TESTING-MATRIX.md](TESTING-MATRIX.md) — gated retail testing
  matrix template (issue #13); empty and not scheduled until the
  trigger watch fires, template alone satisfies no prerequisite.
- [../BOOT-CHAIN.md](../BOOT-CHAIN.md) — boot architecture from secure
  processor and hypervisor to the Linux loader handoff, and why
  14.40 is blocked.
- [../HARDWARE.md](../HARDWARE.md) — PS5 Slim specification and Linux
  driver status on supported firmwares.
- [../KERNEL-DRIVERS.md](../KERNEL-DRIVERS.md) — kernel patch set,
  configuration and driver set used on supported firmwares.
- [../BOOT-MEDIA.md](../BOOT-MEDIA.md) — USB FAT32 boot partition and
  optional M.2 root filesystem layout, with do-not-buy guidance
  while 14.40 is unsupported.
- [../TRIGGER-WATCH.md](../TRIGGER-WATCH.md) — exact primary-source
  criteria that would change the 14.40 verdict, watch checklist and
  false-positive rules (issue #8).
- [../ROADMAP.md](../ROADMAP.md) — milestones M0–M5, gated on
  evidence; first boot (M4) only if the trigger watch fires.
- [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md) — documentation-only
  research: public vulnerabilities and firmware ranges, entry points
  and security boundaries, capability chain jailbreak → kernel →
  hypervisor escape → Linux, gap analysis vs existing public state.
  No exploit development or deployment steps.
- [ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md) — exactly what ElNino
  provides on Slim 14.40, evidence tiers, HV routes assessed, and
  ranked missing capabilities to Linux.
- [BASELINE-14.40.md](BASELINE-14.40.md) — reproducible baseline:
  ElNino audit, theoretical vs reproduced combinations,
  machine-readable privilege matrix + validator, HV tracker,
  milestones not requiring HV bypass.
- [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md) — privilege/boot
  feasibility report: ElNino verified primary-source, privilege
  matrix, HV research and patch conflict, dependency map
  HV → kernel-text → handoff → loader → Linux, confidence levels.
- [KERNEL-BOUNDARY-14.40.md](KERNEL-BOUNDARY-14.40.md) — what kernel
  data R/W + payload execution provide vs what kernel-text/XOM/HV
  still protect, safe offline validation, homebrew without HV,
  minimum Linux capabilities.
- [MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md) — ranked exact
  technical blockers for 14.40 Linux boot and readiness gates R1–R9
  beyond upstream support; upstream support alone is not readiness.
- [../ROUTES-TO-LINUX.md](../ROUTES-TO-LINUX.md) — legitimate publicly
  documented routes to Linux execution and what each proves / does
  not prove for retail Slim 14.40.
- [CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md) — central question: credible public path from kernel data R/W + payloads to Linux privileges on Slim 14.40? Answer no, with vuln classes, patch conflict, feasibility evidence bar, next milestone.
- [HV-DISCLOSURE-WATCH.md](HV-DISCLOSURE-WATCH.md) — automated
  hypervisor disclosure watch over primary sources, explicit
  14.40 classification, dedupe, trigger = investigation only.

- [ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md) — original research track: HV architecture/threat model, vuln classes demonstrated vs theoretical, controlled plan, first three tasks, corpus indexer begun.
- [PATCH-BOUNDARY-TIMELINE.md](PATCH-BOUNDARY-TIMELINE.md) — 14.00/14.10/14.20 reconciliation, confidence, unresolved conflicts.
- [RESEARCH-QUALITY-AUDIT.md](RESEARCH-QUALITY-AUDIT.md) — claim contradictions, unsupported compatibility claims, confirmed/researcher/hypothesis, unresolved questions.

- [ASSUMPTIONS-AND-DIRECTIONS.md](ASSUMPTIONS-AND-DIRECTIONS.md) — 10 unsupported claims audit, unresolved assumptions, unknowns vs ruled out, 3 research directions with measurable criteria.
- [EVIDENCE-INVESTIGATION-14.40.md](EVIDENCE-INVESTIGATION-14.40.md) — three-direction evidence investigation, ranking, kill criteria.
