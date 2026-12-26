# Hypercall validation boundary — 14.xx (fast note, 2026-12-26)

## Findings
- Public catalogue is names/numbers only: 17 vmmcalls 0x0-0x10
  (message, SELF, CPUID, IOMMU x7, TMR, VMCLOSURE/STARTUP_MP/
  DISABLE_STARTUP_MP from 03.00.00.33). No argument, bounds, caller,
  phase or error semantics documented for any firmware, incl. 14.xx.
- Established guarantees are intercept-side, <=2.70 detailed: CR0/CR4
  filtered bits -> injected #GP, MSRPM -> #GP, EFER bits masked,
  RDPRU -> #GP, NPT/GMET authority. None is a hypercall-argument
  validation guarantee, and none is measured on 14.40.
- Post-2.70 evidenced changes: HV separately loaded (not in kernel
  binary); shared QA flags + hypercall vtables in guest .data patched
  3.00; three hypercalls added 3.00; 14.xx HV no longer returns kernel
  #DB/single-step (kstuff-ng no-TF code: arming DR breakpoint raises
  #DB that never returns on 14.xx) — intercept surface demonstrably
  changed, so <=2.70 lists cannot be assumed verbatim on 14.40.
- Public source shows caller side only: loader vmmcall(nr,a0,a1,a2)
  rax/rbx/rcx/rdx wrapper, kernel hv_iommu_* function offsets per fw
  <=13.60. No HV-side validation code is public. Historical TMR
  hypercall misuse (5.00-6.50 loader path, closed 6.50) proves
  validation has failed before; proves nothing about 14.xx.
- Remaining assumptions, all undocumented: same 17 calls on 14.40,
  completeness (no new calls/MMIO), argument bounds/phase/caller
  checks, shared-memory validation, error behaviour.

## Confidence
High that public evidence cannot establish 14.xx hypercall validation
either way. No weakness claimed; absence of documentation is not a bug.

## Next action (safe, off-console)
Wiki/source archaeology sweep: pin every hypercall row to a dated
primary citation and diff kstuff-ng/loader call-site assumptions per
firmware; kill if <5% new facts, then park pending disclosure.

Sources: https://www.psdevwiki.com/ps5/index.php?title=Hypervisor ;
https://github.com/ps5-linux/ps5-linux-loader ;
https://github.com/EchoStretch/kstuff-ng ;
https://github.com/PS5Dev/Byepervisor-Reborn
