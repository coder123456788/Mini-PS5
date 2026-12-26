# Reproducible Baseline — PS5 Slim 14.40 Jailbreak Research

Date: 2026-12-26. Research/documentation only: read-only audit of
primary sources, no exploit development or deployment steps.
Firmware **14.40 preserved, never updated.** Mini PS4 framework and
all prior PS5 research preserved unchanged; PS4 results are not PS5
compatibility evidence.

**Baseline verdict: entry + kernel data R/W + root payloads are
public and porter-reproduced on retail Slim 14.40; hypervisor escape
and Linux boot are not.** Machine-readable form:
[`../../tools/baseline/privilege-matrix.json`](../../tools/baseline/privilege-matrix.json),
enforced by `tools/baseline/validate_baseline.py` (39 tests). The
validator rejects any `linux_boot`/`hv_escape` claim for Slim 14.40
without complete trigger evidence (primary HV escape explicitly
covering 14.40 Slim + loader integration), and rejects widening a
Slim result to other models.

## 1. ElNino audit (primary sources, re-checked 2026-12-26)

Upstream README (commit `e58691ef`) lists 14.00, 14.10, 14.20,
14.22, 14.23, 14.40, 14.42 "Supported" — firmware only, **no
hardware-model matrix**. Listing is an upstream claim, not proof of
every model × firmware combination. No releases/tags; moving main;
tethered runtime state, no persistence.

Provides, per porter writeup (2026-12-25): WebKit entry → syscall
primitive → GPU stale page-table kernel memory R/W → reusable
kernel R/W → credential/`security_flags` patching (uid/gid 0
verified) → jitshm RWX → unsigned ELF payloads (elfldr + Payload
Manager). That is kernel-level root for that boot. It is not
persistence, not bootrom, not hypervisor access. Failure modes
requiring restart-and-retry are documented upstream; **success
rate on 14.40 Slim unknown, no denominator published.**

FPKG layer is separate: official kstuff-ng releases end at 13.60
(experimental 14.xx profiles 14.10–14.23 only, no 14.40/14.42);
community fork ElKerninoStuff claims 14.00–14.42, porter-tested
0.1.3 on Slim 14.40 with ShadowMount+. FPKG progress is not HV
progress. Official kstuff-ng evidences HV still enforcing on
14.xx (hypervisor does not return kernel `#DB`, forcing no-TF
workarounds). A53 work is the FPKG crypto path, not HV escape.

## 2. Firmware/hardware combinations: theoretical vs reproduced

| Combination | Class | Evidence |
|---|---|---|
| Slim 14.40 ElNino entry/kernel/payloads | **Reproduced** (external porter, retail unit, logs+photo, merged 2026-12-24; independent 14.40 report model unstated) | E2, approaching E3; SKU coverage/success rate unknown, not E4 |
| Slim 14.40 FPKG (community kstuff) | Reproduced, separate-experimental | Porter testing; official kstuff-ng not released for 14.40 |
| Slim Digital 14.23, Pro CFI-7000 14.23 | Reproduced (community issues) | Not 14.40 evidence, not widened |
| Retail model-unstated 14.42 | Reproduced (community, workaround+retry) | Porter did **not** test 14.42; weaker than 14.40, never a reason to update |
| 14.00/14.10/14.20/14.22 listed | Theoretical (upstream claim) | No named-model reproduction in audited sources |
| Phat/Pro 14.40 entry | Theoretical | No exact-model evidence checked |
| Slim 14.40 HV escape / Linux boot | Theoretical, **false today** | Known HV bug patched before 14.40; loader ≤13.60, FAQ "No" ≥14.00 |
| Slim/Phat/Pro 13.60 Linux | Reproduced upstream (contrast only) | Selected firmwares; downgrade impossible; says nothing about 14.40 |

Full 18-combination table with source refs in the JSON matrix.

## 3. Privilege-capability matrix (summary)

Available on Slim 14.40: WebKit native execution, kernel **data**
R/W, credential/security-flag patching, unsigned ELF payloads.
Separate-experimental: FPKG signature bypass (community layer).
Not claimed: arbitrary ring-0 kernel code execution.
No: kernel `.text` read/write (XOM defeat), HV memory/VMCB access,
HV escape, bare-metal control, loader support, Linux boot.
Data R/W ≠ text control ≠ HV access. 12 capabilities in JSON.

## 4. HV research tracker

No change vs 2026-12-26 baseline: last known HV bug class
(Byepervisor-Reborn suspend/resume NPT) ≤13.60; patch boundary
14.00 vs 14.10 vs 14.20 reporting conflict unreconciled (now
visibly internal to PSDevWiki tables); 14.40 beyond every version.
Watch: ps5-linux-loader/patches (automated
`tools/upstream-check/`, exact-14.40 trigger only), ElNino
releases/tags, kstuff-ng profile changes, PSDevWiki
Vulnerabilities, Byepervisor successors. Escalate only on trigger
criteria in [`../TRIGGER-WATCH.md`](../TRIGGER-WATCH.md); kstuff/
FPKG progress alone does not escalate.

## 5. Milestones not requiring HV bypass

1. Framework/tooling: bootmedia + hwcompat CLIs, baseline
   validator (this milestone), upstream tracker — tested on
   Mini PS4/VM, Windows test pending (#2/#15).
2. Userspace rehearsal on Mini PS4 (done, #7) and package/boot-log
   artefacts; keep reproducible.
3. Hardware/driver matrix preparation for supported-firmware
   knowledge (`../HARDWARE.md`, `../KERNEL-DRIVERS.md`,
   `TESTING-MATRIX.md` gated template).
4. Homebrew framework development off-console (portable C11,
   tests, CI) without claiming PS5 execution.
5. Research maintenance: re-verify this baseline on ElNino
   release/tag, kstuff profile change, or HV disclosure claiming
   14.xx; update JSON + validator tests in same commit.
6. Readiness gates R1–R9 (`MISSING-CAPABILITIES.md`) rehearsed so
   upstream support alone is never claimed as readiness.

## 6. Reproduce this baseline

```sh
python3 tools/baseline/validate_baseline.py
python3 -m unittest discover -s tools/baseline/tests
make -C homebrew/starter test
python3 tools/upstream-check/upstream_check.py  # exit 0 = no trigger
```

Expected: validator OK (`linux_boot=False, hv_escape=False`,
12 capabilities, 18 combinations, 17 sources), 39 baseline tests
pass, framework suites pass, upstream exit 0.

## Sources (accessed 2026-12-26)

- https://github.com/BreadJS/elnino (commit `e58691ef`)
- https://sidharthify.tech/blogs/blog-25-12-26/
- https://github.com/BreadJS/elnino/issues/1 , /issues/7 ,
  /issues/42 , /issues/65
- https://github.com/EchoStretch/kstuff-ng
- https://github.com/Fenix46/kstuff-ng-14.23/releases
- https://github.com/ps5-linux/ps5-linux-loader
- https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities
- https://github.com/PS5Dev/Byepervisor-Reborn
