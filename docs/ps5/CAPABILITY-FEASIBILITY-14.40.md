# Jailbreak capability feasibility — PS5 Slim 14.40

Checked 2026-12-26. Research only: no exploit development, no
deployment steps, no console experiment. Firmware 14.40 preserved.

## Central question

Is there a credible, publicly documented path from our verified
kernel data read/write and payload execution capabilities to the
additional privileges required for Linux boot?

## Answer

**No.** Confidence high (~90%+) for "no public documented path".
Kernel data R/W + userland payload execution is a *prerequisite*
for the known modern hypervisor exploit class, but the specific
HV flaw it fed into is documented as patched before 14.40. This
does not rule out a private/undisclosed HV bug; it rules out
claiming feasibility from public evidence today.

Linux needs control above GameOS: defeating nested paging/XOM
and HV control of CPU, translation, DMA/IOMMU and processor
startup. `ps5-linux-loader` is a payload "implementing HV
exploits", supports selected firmwares through 13.60 only, and
answers "No" for >=14.00. ElNino satisfies only the prior layer:
WebKit entry, kernel data R/W, elfldr/payload execution on Slim
14.40 (porter end-to-end, success rate unknown, no HV claim).

## Why kernel R/W stops at data

The HV runs GameOS as an AMD SVM guest; nested page tables in
HV-only memory are the ultimate authority on physical permissions,
with GMET and CR/MSR filtering. Usermode XOM can be disabled via
guest PTE edits with kernel R/W; kernel XOM "will likely require
compromising the hypervisor or circumventing with some form of
hardware attack, as the page tables are shadowed with nested
paging" (PSDevWiki XOM). Without HV bypass, attackers are
"essentially limited to data-only attacks" (PSDevWiki
Vulnerabilities; SpecterDev hardwear.io 2023: HV unreadable with
kernel R/W, kernel code integrity needs an HV bug).

## Vulnerability classes, firmware applicability

Demonstrated historically, patched/not shown on 14.40:

- **Original Byepervisor (<=2.70, patched 3.00):** shared HV/guest
  jump tables and QA-flag rest-mode state, from when HV was
  in-kernel. Dead for 14.40 except as history.
- **Byepervisor-Reborn S3-resume AP-launch (demonstrated
  13.20/13.60, 13.00 untested):** `startup_mp` hypercall launched
  AP cores under an insecure root-0 NPT mapping HV physical
  memory, giving HV/VMCB R/W and XOM-off. Repo: bug 6.xx-13.60,
  14.00 "could work with modifications, not provided".
  PSDevWiki chains table: "NA on 14.00+"; serial table HV no for
  14.20-14.42.
- **Older HV bugs:** TMR editing (5.00), HV heap OOB (6.50),
  Local APIC/secure exception (8.00), MP4/A53 code exec (11.60).
  All patched far below 14.40.

Patch-boundary conflict, resolved as far as sources allow:
Sonic-Iso (S3 writeup author) named the specific fix on 14.10 —
root-0 NPT no longer maps HV physical memory. PSDevWiki hedges
"patched on 14.00 or 14.10". "HV patched in 14.2X" conflates the
verified 14.20 A53/FPKG patch. Confidence medium-high the
`startup_mp` path died in 14.10, medium on 14.00 in-principle,
low on survival to 14.20. For 14.40 it is moot: every account
places the patch at or before 14.20.

Demonstrated on/including 14.40, insufficient for Linux:

- **GPU DMA / stale GPU PTE:** kernel data R/W through 14.42.
  A delivery/data primitive; no public show of kernel-text
  write, VMCB edit, NPT disable, IOMMU reprogramming or handoff.
- **kstuff no-TF:** HV no longer returns kernel #DB on 14.xx;
  no-TF data-oriented patching/FPKG works around enforcement.
  Adaptation to a tightened boundary, not escape of it.
- **ElNino kernel chain:** entry + data R/W + payloads, above.

Theoretical/unproven for retail 14.40:

- Generic external DMA/IOMMU bypass: no public PS5 demonstration;
  GPU DMA does not prove external devices unisolated.
- AMD PSP: pAMDora (39C3) showed severe PSP flaws on related
  desktop SoC, speaker explicitly not a console demonstration;
  catalogued PS5 PSP disclosure needed prior HV compromise
  (<=2.70). Silicon relevance plausible, transfer unproven.
- Zen 2 side channels (Zenbleed/Inception/Retbleed): real CPU
  classes, PSDevWiki lists PS5 status untested; even success is
  information disclosure, auxiliary to another bug. EntrySign
  needs host ring-0 admin, which a guest kernel is not.
- Devkit/TestKit: trust/package/debug differences, not HV-off;
  9.60 retail/devkit x86 kernel+HV reported byte-identical.
  Research accelerator, not a retail Linux route.
- Private kstuff/FPKG claims (e.g. promised 1 Jan 2027 release):
  kernel/kstuff claims are not HV evidence; no public verified
  HV demonstration on 14.40.

## Theory vs demonstrated

| Claim | Status |
|---|---|
| HV escape <=2.70 / 13.20-13.60 | Demonstrated, public code |
| Reborn bug present 14.00 | Plausible theory, unimplemented |
| Reborn bug present 14.10+ | Contradicted by named patch |
| Any HV path on 14.40 from kernel R/W | No credible documented path |
| Undiscovered/private HV bug 14.40 | Possible, purely speculative |

## Evidence that would establish feasibility

Any one, primary-source and exact Slim 14.40:

1. HV memory/VMCB R/W or NPT modification demonstrated, or
2. Kernel .text plaintext dump / XOM-off proof via public chain, or
3. `ps5-linux-loader` (or successor) listing 14.40 Slim support
   with loader integration, reversing the >=14.00 "No".

kstuff/FPKG progress, kernel R/W improvements, private claims
without artifacts, and <=14.00 HV theory do **not** meet this bar.
Even then R1-R9 readiness gates apply; upstream support alone is
not readiness for this console.

## Single most valuable next research milestone

**HV-disclosure watch with pre-registered trigger criteria:**
keep `tools/upstream-check/` + baseline validator as the tripwire
for the three evidence items above (ElNino release/tag, kstuff
profile change is *not* a trigger, HV disclosure claiming 14.xx
is), and re-verify this doc only when a trigger fires. Rationale:
every other lane (kernel, kstuff, homebrew, boot media) is
already at its public ceiling; the only event that changes
feasibility is a new HV vulnerability disclosure, and being able
to recognise it within hours — vs false positives — is the
highest-value capability we can build without inventing an
exploit. Secondary value: original userland homebrew on the
payload surface, never reported as Linux progress.

## Sources

- https://github.com/BreadJS/elnino
- https://sidharthify.tech/blogs/blog-25-12-26/
- https://github.com/ps5-linux/ps5-linux-loader
- https://github.com/PS5Dev/Byepervisor-Reborn
- https://www.psdevwiki.com/ps5/index.php?title=Hypervisor
- https://www.psdevwiki.com/ps5/XOM
- https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities&oldid=4917
- https://www.psdevwiki.com/ps5/Exploit_Chains
- https://www.psdevwiki.com/ps5/Serial_Number_guide
- https://wololo.net/2023/06/11/ps5-hacks-specterdevs-hardwear-io-presentation-slides-available/
- https://events.ccc.de/congress/2025/hub/de/event/detail/opening-pamdora-s-box-and-unleashing-a-thousand-paths-on-the-journey-to-play-beatsaber-custom-songs
- https://github.com/Fenix46/kstuff-ng-14.23/releases
