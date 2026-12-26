# New surface: Local APIC identity / security-interrupt configuration (14.40)

Static/offline only. No exploit work, no console testing. Parked avenues
(root-0 resume, hypercall validation, DMA/PSP, TF/#DB) not reopened.

## Boundary map (brief)

Userland (XOM, signed SELF) → GameOS kernel (guest CPL0, data R/W
demonstrated 14.40 Slim via ElNino-class chains, .text XOM) → HV
(NPT/GMET/xotext, CR/MSR intercepts, IOMMU ownership, ≤2.70 detailed,
separately loaded after) → PSP/secure loader. Firmware changes: 3.00
HV separate + startup_mp/vmclosure; 6.00 kernel .data write panic;
8.00 APIC/#SX bug patched; 14.10 root-0 NPT fix; 14.xx #DB withheld.

## Candidate ranking (independent surfaces)

| Candidate | Evidence | 14.40 relevance | Artifacts | Verdict |
|---|---|---|---|---|
| **Local APIC config / #SX delivery** | Demonstrated HV code-exec ≤7.61, patched 8.00 | Patch shape unknown; APICBASE state on 14.xx undocumented | Wiki disclosure, loader/kstuff source | **Chosen** |
| SELF-load state (START/FINISH) | Names only | Unknown | kstuff fself (caller side) | Hypercall-adjacent, parked rule |
| CPUID/PS4-mode emulation | Names + VMEXIT_CPUID ≤2.70 | Low | Sparse | Weak artifacts |
| XOM page granularity ("most cases") | One qualifier | Medium | Wiki only | No measurable artifact |
| VM closure | Name only, 3.00+ | Unknown | None public | No artifact |

## Assumption investigated

Guest kernel cannot reconfigure Local APIC identity (APICBASE MSR
0x1B: base, enable, x2APIC, BSP flag) in a way that changes
security-interrupt (#SX) delivery into HV context on 14.40.

## Evidence

- ≤7.61: modifying Local APIC MSR (BSP flag) enabled security
  interrupts; combined with HV IDT lacking IST, #SX handling gave HV
  code execution. Disclosed 2026-06-30, patched since 8.00.
  https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities&oldid=4804
- ≤2.70: MSR protection via MSRPM bitmap, violations inject #GP;
  EFER masked exception. Whether 0x1B is in the protected set is not
  stated on the page (parsed map is an external paste).
  https://www.psdevwiki.com/ps5/index.php?title=Hypervisor
- 6.50–7.61 loader path writes MSR_APICBASE as part of its HV-defeat
  sequence (researcher source, ≤7.61 only).
- Fenix46/kstuff-ng-14.23 @ a71eb42: 14.40 offsets profile exists
  (`src/core/offsets/14_40.h`, wrmsr gadget offset present) but the
  tree contains **zero** APICBASE/APIC references in src/ — no 14.xx
  evidence either way. Its wrmsr use is SF_MASK (0xc0000084) only
  (`src/core/r0gdb.c:422,555`).

## Known vs unknown

Known: APIC configuration was once a genuine kernel→HV crossing;
a patch landed at 8.00. Unknown: whether the 8.00 fix (a) protected
MSR 0x1B in MSRPM, (b) fixed HV IDT/IST handling, (c) filtered BSP/
security-interrupt enable, or some combination — and therefore
whether guest APICBASE writes are even intercepted on 14.40.
Undocumented ≠ vulnerable; no weakness claimed.

## Why different

Parked work covered resume NPT, hypercall arguments, DMA/IOMMU/PSP,
and #DB delivery. This is interrupt-controller configuration state —
a distinct hardware surface with a demonstrated historical crossing
and an uncharacterised patch, not a variation of those reports.

## Safe next experiment (offline)

Static census across public payload/loader trees (kstuff-ng,
Fenix46 14.xx, ps5-linux-loader, Byepervisor) for every APICBASE
(0x1B) read/write and APIC MMIO/x2APIC MSR (0x800–0x85F) reference,
tabulated by firmware family, plus retrieval of the ≤2.70 parsed
MSRPM to check 0x1B coverage. Pure source analysis.

## Success / kill criterion

Success: census shows APICBASE writes succeeding (assumed) on
≥8.00 firmware in maintained code, or MSRPM shows 0x1B unprotected
≤2.70 with no documented change — either makes 14.40 APIC state a
live, evidence-backed unknown worth a disclosure-watch trigger.
Kill: census shows APICBASE treated as protected/faulting on ≥8.00,
or the 8.00 patch is documented as MSRPM protection of 0x1B — park
like the other avenues, watch only.
