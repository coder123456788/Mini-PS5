# Kernel privilege boundary investigation — PS5 Slim 14.40

Checked 2026-12-26. Research only: no exploit development, no
deployment steps, no console experiment recommended. Firmware 14.40
preserved. Mini PS4 framework untouched. Verdict unchanged:
**jailbreak entry public/experimental, hypervisor escape missing,
Linux boot not feasible publicly.**

Machine-readable form: `boundary_operations` +
`minimum_linux_capabilities` in
`tools/baseline/privilege-matrix.json`, enforced by
`tools/baseline/validate_baseline.py`, rendered by
`tools/baseline/boundary_report.py`.

## 1. What verified kernel data R/W + payload execution provide

Verified (E2, porter end-to-end on retail Slim 14.40, success rate
unknown — see BASELINE-14.40.md):

- Read/write kernel **data** structures.
- Patch process credentials/security flags (uid/gid 0 verified).
- Execute unsigned ELF payloads in GameOS **userland** via a payload
  loader. The public payload SDK targets exploited PS5s and elfldr
  is a userland ELF loader; payloads are ordinary processes with
  elevated credentials, not ring-0 code.

Documented generally, **not verified for Slim 14.40 by this
project** (E1, hypothesis/documented): disabling *usermode* XOM by
editing guest PTEs with kernel R/W (PSDevWiki XOM page). Recorded
in the matrix as `documented-unverified`, deliberately not
`provided`.

## 2. What remains protected, and by what

| Operation | Enforcing layer |
|---|---|
| Read kernel .text plaintext | Kernel XOM (xotext) |
| Write/patch kernel .text | Hypervisor nested paging (NPT/SLAT) |
| Arbitrary ring-0 code execution | HV code-integrity enforcement |
| Freely modify CRs/MSRs (WP, SMAP/SMEP, EFER) | HV CR/MSR intercepts |
| Modify nested page tables | HV-owned NPT |
| Access HV memory/VMCB, run HV code | Hypervisor itself |
| Reprogram IOMMU / unrestricted DMA | HV-owned IOMMU + hypercalls |
| Bare-metal Linux handoff | All of the above |

Architecture (publications): the PS5 hypervisor is a small
virtualization-based-security monitor over the GameOS guest kernel,
protecting kernel code integrity and enforcing xotext/XOM using AMD
SVM features — nested page tables, guest-mode execute trap, CR/MSR
intercepts — and managing the IOMMU (PSDevWiki Hypervisor page;
SpecterDev, hardwear.io USA 2023). Caveat: detailed in-kernel HV
documentation covers firmware ≤2.70; later HV is separately loaded.
Design extrapolation to 14.40 is labelled inference, but the
*outcome* on 14.40 is directly evidenced: no public claim crosses
these boundaries, and kstuff-class layers work around HV
enforcement rather than removing it (FEASIBILITY-14.40.md).

SpecterDev's summary of the post-exploitation ceiling while the HV
is intact: attackers are essentially limited to **data-only
attacks**; XOM cannot be disabled with arbitrary kernel R/W
directly; the HV is unreadable with kernel R/W. That is exactly
the boundary ElNino sits on.

Kernel XOM specifically: PSDevWiki states disabling kernel XOM
will likely require compromising the hypervisor or a hardware
attack, because page tables are shadowed by nested paging — a
chicken-and-egg problem for kernel reverse engineering.

## 3. Safe validation without risking the console

Documented, offline methods used by this project (no console
experiment needed or recommended):

1. **Source audit** — check each matrix row against cited primary
   sources (ElNino repo/porter report, payload SDK/elfldr,
   PSDevWiki, SpecterDev talk, loader README).
2. **Machine validation** — `validate_baseline.py` rejects flipping
   a protected operation to `provided` while its capability is
   `no`/`not-claimed`, tier inflation, and missing rows;
   `boundary_report.py --check` renders the verdict.
3. **Upstream tracking** — `tools/upstream-check/` watches for the
   only evidence that would change rows: primary HV-escape
   disclosure explicitly covering Slim 14.40 + loader integration.
4. **Contrast rows** — ≤13.60 Linux support proves what the full
   chain looks like when the HV boundary *is* crossed; it is not
   evidence for 14.40 and downgrading is impossible.

Anything requiring running untrusted payloads on the retail
console is out of scope for validation here; the porter's and
community reports are the evidence, tiered as such.

## 4. Homebrew without hypervisor access — yes, useful

Payload execution inside GameOS is a real development surface that
needs no HV bypass: original userland homebrew via the payload
SDK (dynamic linking, hello-world samples), file/log services,
diagnostics, and the project's own portable C11 framework tested
on Mini PS4. Limits are equally clear: no kernel-text patching, no
drivers, no bare-metal, FPKG signature bypass is a separate
experimental layer and not HV progress. Homebrew milestones must
never be reported as Linux progress.

## 5. Minimum additional capabilities for genuine Linux boot

In dependency order (matrix `minimum_linux_capabilities`, all
`missing`):

1. Hypervisor crossing on exact Slim 14.40.
2. Kernel .text control / XOM defeat.
3. Bare-metal CPU/memory handoff (resume path).
4. Linux loader integration shipped for 14.40 Slim.
5. Retail Slim hardware/driver validation (R1–R9 gates,
   MISSING-CAPABILITIES.md) — upstream support alone is not
   readiness.

## Sources

- PSDevWiki Hypervisor: https://www.psdevwiki.com/ps5/index.php?title=Hypervisor
- PSDevWiki XOM: https://www.psdevwiki.com/ps5/XOM
- SpecterDev, hardwear.io USA 2023: https://www.hardwear.io/usa-2023/speakers/specter.php
- Payload SDK: https://github.com/ps5-payload-dev/sdk
- elfldr: https://github.com/ps5-payload-dev/elfldr
- Project: BASELINE-14.40.md, FEASIBILITY-14.40.md,
  ELNINO-DEEP-DIVE.md, MISSING-CAPABILITIES.md
