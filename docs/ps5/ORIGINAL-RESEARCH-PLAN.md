# Original PS5 Slim 14.40 security research track

Goal: investigate whether a new hypervisor vulnerability can be
*discovered* (not only awaited). Scope here is planning + safe static
tooling only. No exploit/PoC development, no console experiments,
firmware 14.40 untouched, disclosure watch keeps running.

## Architecture model (public sources, confidence high model / medium detail)

Single-guest virtualisation-based security: GameOS usermode + kernel
run as guest; HV is highest x86 privilege. Core assumption: guest
kernel may be compromised, so kernel-text integrity (XOM/xotext,
write protection, CR/MSR filtering, HV-owned nested page tables,
IOMMU) must not depend on the kernel. PSP/secure modules are a
separate boundary; HV compromise ≠ PSP/key compromise publicly.
Sources: PSDevWiki Hypervisor/Vulnerabilities, Byepervisor,
Byepervisor-Reborn, ps5-linux-loader.

Trust boundaries: usermode→kernel; **kernel→HV (decisive)** via
hypercalls/intercepts/shared state/suspend-resume/IOMMU requests;
HV/GameOS→PSP mailbox; devices/DMA→memory via IOMMU.

## Vulnerability classes

Demonstrated historically: shared guest/HV state (1.xx–2.xx);
suspend/resume nested-paging window (13.20/13.60, patched
14.00/14.10, exact point ambiguous). Consequence class: XOM defeat →
kernel patch → Linux ≤13.60.
Theoretical audit surfaces, **no modern public demonstration**:
hypercall argument validation (IOMMU/SELF/CPUID/VM-closure),
shared-memory TOCTOU beyond known cases, IOMMU/DMA isolation,
CR/MSR/VMCB gaps, PSP mailbox, side channels. Plausible surfaces
are not evidence usable bugs exist on 14.40.

## Open-source research inventory (primary, read-only study)

ps5-linux-loader + patches (≤13.60, ≥14.00 unsupported),
PS5Dev/Byepervisor-Reborn, EchoStretch/Byepervisor + kstuff-ng,
BreadJS/elnino (14.40 kernel, no HV), PSDevWiki. Study = reading,
claim extraction, diffing public metadata; never running payloads
on the target console as part of this track.

## Controlled plan / safe off-console experiments

1. Corpus claim audit (below) — contradictions and tier gaps.
2. Public-source diffing: loader/Byepervisor commit history vs
   firmware tables; patch-boundary timeline reconstruction.
3. Static modelling: hypercall/boundary state machine from public
   docs, property checks in Python (no console code).
4. Mini PS4/VM analogues for tooling only; results never claimed
   as PS5 evidence.
Stop rules: any step needing console execution, firmware change,
or exploit construction is out of this track and needs explicit
separate decision.

## First three concrete tasks (ranked)

1. **Corpus indexer + claim audit** — BEGINNING NOW, implemented:
   `tools/research-corpus/corpus_index.py` extracts firmware/
   capability/tier claims from local public docs, hashes sources,
   never upgrades unknown claims. First run: 12 docs, 221 claims,
   36 mention 14.40, 172 tier-unknown (the audit backlog).
2. Patch-boundary timeline: reconcile 14.00 vs 14.10 vs 14.20
   accounts from primary commits/wiki revisions, evidence table.
3. Boundary state-machine model + property tests from public HV
   docs (suspend/resume, hypercall surfaces as abstract states).

## Evidence bar

A finding counts only with primary source, exact firmware/model,
reproduction tier, and validator/watch trigger update. Absence of
public 14.40 HV escape (high confidence) ≠ proof none exists.

## Inventory findings (2026-12-26)

Public HV ceiling 13.60 (Byepervisor-Reborn, ps5-linux-loader
GPL-3.0); public kernel ceiling 14.42 (ElNino GPL-3.0, incl 14.40);
14.xx kstuff experimental profiles, not HV escape. Notable:
gzimbric HV porting evidence tooling (MIT, 11.60 validated),
soniciso1 S3 writeup (patched 14.10 reported), Relapse kernel
7.00-13.60, Kraken 14.00-14.10 alpha. Public source != open
source: several repos have no licence detected, reuse not assumed.
