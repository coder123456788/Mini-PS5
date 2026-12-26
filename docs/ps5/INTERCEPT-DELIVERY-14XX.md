# 14.xx exception/intercept-delivery audit (static, offline)

Sources: Fenix46/kstuff-ng-14.23 @ `a71eb42`, EchoStretch/kstuff-ng @ `9f6636e`.
No live testing, no exploit work. Researcher claims, not our measurement.

## Before/after

| Vector | ≤13.60 (TF path) | 14.xx (no-TF path) | Evidence |
|---|---|---|---|
| #DB (1) kernel-mode, TF single-step / DR watchpoint | Delivered to guest; normal debug-register/single-step paths complete | **Withheld**: "hypervisor does not return a kernel-mode #DB" | Fenix README:92; `src/kelf_notf.inc:1`; `src/core/r0gdb.c:366`; `src/uelf/utils.c:817` |
| #BP (3) int3 at CPL0 | Delivered | **Delivered**: gadget return raises #BP back into KELF, handler checks RIP | `src/kelf_notf.inc:50`; `src/uelf/utils.c:615-618` |
| #GP (13) | Delivered | **Delivered**: lock-owner poisoning / iret faults reach hooks; stock path for unknown sites | `src/uelf/shared_area.h:112,178`; `src/uelf/fself.c:1184,1632`; `src/uelf/main.c:576` |
| #DB/#BP/#GP handling | Real delivery | **Emulated** where needed: UELF injects fake exception frames; DR read reports reset state; CR3/CR0 via savectx/resumectx + ret gadgets instead of single-step | `src/uelf/main.c:500`; `src/uelf/utils.c:782`; `src/kelf_notf.inc:43`; README:98 |
| Other vectors (#PF/#UD/#SS/#BR/#AC/#XM/NMI/#MC…) | — | **Unknown**: no delivery semantics documented in either tree | absence in source grep |
| User-mode #DB | — | **Unknown**: claims are kernel-mode only | README:92 wording |

Old TF path retained behind `KSTUFF_KELF_NO_TF=0` (Makefile:19, README build
switch); e.g. single-stepped `MOV RAX,CR0` iret frame EFLAGS `0x102` in
`src/kelf.asm` (%else branch). No-TF is default on the Fenix branch.

## Confirmed differences

- Exactly one demonstrated architectural difference: kernel-mode #DB
  withholding on 14.xx, forcing ret-terminated gadgets / savectx-resumectx.
- Neighbouring #BP and #GP still deliver on 14.xx — this is a narrow #DB
  change, not a blanket intercept-delivery redesign, on available evidence.

## Unknowns (14.40 specifically)

- 14.40 has an offsets profile (`src/core/offsets/14_40.h`, START_FW(1440))
  and is listed among supported A53 profiles (README:84), but A53 layout is
  assumed from 14.23 placement with live re-verification (README:85), and
  hardware verification stated is retail 14.10 only (README:114).
- No source establishes #DB behaviour measured on 14.40 itself, user-mode
  #DB, or any other vector's 14.xx delivery. Withholding mechanism
  (HV intercept vs guest config) is not documented.

## Kill criterion

Met: only demonstrated change is #DB withholding. **Park this avenue.**
No wider vulnerability class inferred; workaround ≠ escape. Revisit only on
primary 14.xx intercept-delivery disclosure (disclosure watch).
