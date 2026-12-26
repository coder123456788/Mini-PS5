# Research-Quality Audit — PS5 Slim 14.40 Corpus

Date: 2026-12-26. Scope: the 12 tracked documents in `docs/ps5/` at
commit `175f0fa`, audited as research claims, not re-litigated as
exploit research. No console experiment, no network fetch, and no
claim in this audit upgrades any capability. Firmware 14.40 posture
is unchanged ([README.md](README.md)).

**Headline verdict: the corpus's central conclusion is sound and
consistently scoped — ElNino-class entry/kernel-data/payload access
is reported on retail Slim 14.40, and no public hypervisor escape or
Linux loader support covers 14.40 ([BASELINE-14.40.md](BASELINE-14.40.md),
[FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
<https://github.com/ps5-linux/ps5-linux-loader>). The quality risks
are around the edges: one stale self-count, two incompatible E-tier
definitions, a drifting definition of "Verified", several
range/profile statements that read wider than the tested points
behind them, and an indexer whose line-level tiers must never be
quoted as evidence tiers ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
[ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
[JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).**

## 1. Method and reproducibility

```sh
python3 tools/research-corpus/corpus_index.py --summary docs/ps5
python3 tools/research-corpus/audit_claims.py --summary docs/ps5
python3 -m unittest discover -s tools/research-corpus/tests
```

Run over the 12 tracked `docs/ps5/` documents at `175f0fa` (before
this audit document itself joined the corpus, which necessarily
changes later counts), the indexer returns **198 claims, 35
mentioning 14.40, 151 tier-unknown**, with tiers verified 31 /
experimental 6 / theoretical 4 / patched 5 / unsupported 1 / unknown
151, and capabilities hypervisor_escape 57, payload_execution 40,
kernel_text 31, kernel_rw 24, linux_boot 23, nested_paging 23,
iommu 19, psp 18 (tool: [`corpus_index.py`](../../tools/research-corpus/corpus_index.py)).

That does **not** reproduce the corpus's own first-run statement of
"12 docs, 221 claims, 36 mention 14.40, 172 tier-unknown"
([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)). Either the
first run covered a different file set or the documents changed
after it; as written, the numbers are stale and must not be cited.
Self-counts inside a growing corpus are inherently perishable —
record the command and commit, not just the count
([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)).

Each document was then read in full and cross-checked claim by
claim; the mechanical pass is the new
[`audit_claims.py`](../../tools/research-corpus/audit_claims.py)
(§7). Every conclusion below links a repository document or a
primary URL; where a conclusion is about a document's wording, the
document is the source.

## 2. What the indexer actually measures (and its blind spots)

The indexer extracts *lines containing a capability keyword*, with
firmware strings and a tier guessed from nearby wording
([`corpus_index.py`](../../tools/research-corpus/corpus_index.py)).
On this corpus that means:

- **141 of 198 claims name no firmware at all**, and 151 of 198 are
  tier-unknown, so the headline claim count is mostly unscoped,
  un-tiered lines, not 198 findings
  ([`corpus_index.py`](../../tools/research-corpus/corpus_index.py)).
- **37 claim lines are headings or missing/required/conditional
  statements** ("Linux loader integration shipped for 14.40 Slim"
  as a missing-capability list item), counted identically to
  existence claims ([KERNEL-BOUNDARY-14.40.md](KERNEL-BOUNDARY-14.40.md),
  [`audit_claims.py`](../../tools/research-corpus/audit_claims.py)).
- **Negation blindness:** "no publicly verified hypervisor escape
  exists for 14.40" is tiered `verified`, as is "No hypervisor
  escape for 14.40 (Verified blocker)" — the tier describes the
  *absence*, and any consumer reading tier+capability+firmware as
  "capability present" inverts the corpus's main conclusion
  ([README.md](README.md), [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
- **Mixed-tier lines:** 13 lines carry two or more tier vocabularies
  (e.g. verified working ≤13.60 *and* seems patched 14.00/14.10);
  the indexer keeps only the first tier in its precedence order,
  which puts `verified` ahead of `patched`/`unsupported`
  ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
  [`corpus_index.py`](../../tools/research-corpus/corpus_index.py)).
- **Line-wrap and keyword gaps:** wrapped sentences split firmware
  from capability across lines; "HV bypass", "hypervisor bypass",
  "boot Linux" and "Linux ❌" match no capability pattern, while
  source-list URL lines match because the URL contains
  "Byepervisor"/"XOM" (3 such lines) — coverage is biased toward
  documents that happen to use the indexed vocabulary
  ([PREREQUISITES.md](PREREQUISITES.md),
  [MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md),
  [`corpus_index.py`](../../tools/research-corpus/corpus_index.py)).
- **Document coverage is uneven:** TESTING-MATRIX contributes 1
  extracted claim and MISSING-CAPABILITIES 3, despite both being
  dense with scoped hypothesis/blocker rows; four documents
  (README, MISSING-CAPABILITIES, HV-DISCLOSURE-WATCH,
  ORIGINAL-RESEARCH-PLAN) contain claims but zero URLs, relying on
  cross-references whose targets carry the primary sources
  ([TESTING-MATRIX.md](TESTING-MATRIX.md),
  [MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md),
  [HV-DISCLOSURE-WATCH.md](HV-DISCLOSURE-WATCH.md),
  [ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)).
- **Repetition inflates independence:** the same verdict is restated
  across most documents from 30 unique URLs (71 URL mentions); 198
  lines are not 198 independent observations, and the corpus should
  never be summarised that way ([BASELINE-14.40.md](BASELINE-14.40.md),
  [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
  [CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md)).

Conclusion: the indexer is fit for its stated purpose — making the
corpus auditable and surfacing candidates — and unfit as an
evidence counter; its own README's "unknown stays unknown" rule
needs a companion "verified stays scoped"
([`tools/research-corpus/README.md`](../../tools/research-corpus/README.md)).

## 3. Contradictions

### 3.1 Real internal inconsistencies (fix in corpus)

1. **E-tier definitions conflict.** ELNINO-DEEP-DIVE defines E3 as
   independent replication and E4 as broad quantified reliability;
   JAILBREAK-RESEARCH defines E3 as an integrated release meeting
   the upstream support definition and E4 as independent
   replication/own testing. The same E3 label therefore means
   different evidence in two documents that cite each other
   ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
2. **E-tier application conflicts.** "ElNino supports 14.40" is
   graded E3 while "Works on PS5 Slim 14.40" is E2 approaching E3
   on substantially the same evidence, the independent report not
   consistently identifying the variant; JAILBREAK-RESEARCH grades
   entry/kernel E2 and HV "below E0", while ELNINO-DEEP-DIVE grades
   HV/Linux on 14.40 "E0 / unsupported" — E0 is defined as a claim,
   so both "below E0" and "E0" misdescribe a verified absence in
   checked sources ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
   <https://github.com/BreadJS/elnino/issues/65>).
3. **"Verified" drifts.** JAILBREAK-RESEARCH and TESTING-MATRIX
   define Verified as stated in a primary source checked for that
   document; MISSING-CAPABILITIES defines it as stated in an
   existing project document citing a primary source — second-hand
   verification under the same label, in the document with no URLs
   of its own ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
   [TESTING-MATRIX.md](TESTING-MATRIX.md),
   [MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md)).
4. **Stale corpus self-count** (221/36/172 vs reproduced
   198/35/151), §1 ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)).
5. **Patch-boundary confidence differs by document.**
   CAPABILITY-FEASIBILITY "resolves" the boundary to medium-high
   confidence the `startup_mp` path died in 14.10, while
   FEASIBILITY, JAILBREAK-RESEARCH and PREREQUISITES keep the exact
   firmware unpinned/unreconciled at medium confidence; the
   stronger document also omits the Sonic-Iso writeup from its
   source list and asserts without a citation that "HV patched in
   14.2X" conflates a verified 14.20 A53/FPKG patch
   ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
   [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
   [PREREQUISITES.md](PREREQUISITES.md),
   <https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>).
6. **Unbased confidence numbers.** "Confidence high (~90%+)" and
   high/medium/medium-high labels appear with no calibration,
   base rate, or citation on the line; they are editorial emphasis,
   not measured probabilities, and should be labelled as such or
   dropped ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
   [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
   [ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)).

### 3.2 Source conflicts the corpus correctly flags (keep flagged)

7. **HV patch boundary 14.00 vs 14.10 vs 14.20**, including the
   PSDevWiki serial table marking 14.00–14.10 Hypervisor ✅ /
   Linux ❌ against the Vulnerabilities page's "seems patched on
   14.00 or 14.10" and Exploit Chains' "NA on 14.00+" — genuinely
   unreconciled in the sources, immaterial to 14.40, and correctly
   never written as settled ([PREREQUISITES.md](PREREQUISITES.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
   <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>,
   <https://www.psdevwiki.com/ps5/Serial_Number_guide>,
   <https://www.psdevwiki.com/ps5/Exploit_Chains>).
8. **Heading ranges wider than tested ranges** — FontRanges
   7.00–14.42 heading vs 14.00–14.42 tested, Blu-Point ≤14.23 vs
   tested 4.03–14.00 with 14.40 unknown, Lua/Y2JB capability-table
   ✅ rows vs detail pages ≤13.60 — all flagged unreconciled in the
   corpus; the residual risk is quotation of the wide range
   without its flag ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
   <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>).
9. **Official vs community kstuff on 14.xx** — official releases
   end at 13.60 with experimental main-branch profiles, the
   community fork ships 14.00–14.42 profiles, and the capability
   table marks Kstuff ✅ without distinguishing them; the corpus
   flags this, but any summary saying "kstuff supports 14.40"
   without naming the fork reintroduces the contradiction
   ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
   <https://github.com/EchoStretch/kstuff-ng/releases>,
   <https://github.com/Fenix46/kstuff-ng-14.23/releases>).

### 3.3 Apparent contradictions resolved by scope (state the scope)

10. **"Supported" vs tested for ElNino:** the upstream list
    (14.00, 14.10, 14.20, 14.22, 14.23, 14.40, 14.42) is
    firmware-only with no model matrix, the porter tested Slim
    14.40 and explicitly did not test 14.42, so "public kernel
    ceiling 14.42" in the research plan overstates a listing as a
    tested ceiling ([BASELINE-14.40.md](BASELINE-14.40.md),
    [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
    [ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
    <https://github.com/BreadJS/elnino>,
    <https://sidharthify.tech/blogs/blog-25-12-26/>).
11. **Loader range shorthand:** "support ends at 13.60" and
    "3.00–13.60" compress a *selected*-firmware list (Phat/Slim
    selected 3.00–13.60, Pro selected 11.00–13.60); the shorthand
    is safe for the 14.40 verdict and unsafe as a compatibility
    statement for any specific ≤13.60 unit
    ([README.md](README.md), [PREREQUISITES.md](PREREQUISITES.md),
    [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
    <https://github.com/ps5-linux/ps5-linux-loader>).
12. **HV mechanism detail is ≤2.70-scoped** (in-kernel HV) while
    the architecture claim is applied to 14.40; most documents
    label the extrapolation inference, but KERNEL-BOUNDARY's
    per-operation "enforcing layer" table assigns specific layers
    (kernel XOM vs nested paging vs CR/MSR intercepts) without
    per-row sources, reading firmer than the labelled inference
    around it ([KERNEL-BOUNDARY-14.40.md](KERNEL-BOUNDARY-14.40.md),
    [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
    <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>,
    <https://www.psdevwiki.com/ps5/XOM>).

## 4. Unsupported firmware-compatibility claims

"Unsupported" here means the corpus line asserts compatibility
wider than the test evidence the corpus itself records; the fix is
narrower wording, not necessarily deletion.

| Claim as written | Evidence actually recorded | Audit wording |
|---|---|---|
| "kernel data R/W through 14.42" (GPU DMA/stale PTE) ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md)) | Porter-verified on Slim 14.40; GPU DMA documented unpatched as of 12.00 with 14.40 "not individually stated"; 14.42 entry intermittent, porter-untested ([FEASIBILITY-14.40.md](FEASIBILITY-14.40.md), [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)) | "verified on Slim 14.40 by the porter; listed/profiled to 14.42, not porter-tested there" |
| "public kernel ceiling 14.42 (ElNino … incl 14.40)" ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)) | Firmware listing only, no model matrix, 14.42 untested by porter ([BASELINE-14.40.md](BASELINE-14.40.md), <https://github.com/BreadJS/elnino>) | "highest listed firmware 14.42; highest porter-tested Slim firmware 14.40" |
| "Kraken 14.00-14.10 alpha", "Relapse kernel 7.00-13.60" ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)) | Kraken retail-verified 14.00 only, 14.10 untested; Relapse ?5.00?–13.60, maybe patched 14.00 ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)) | carry the tested/uncertain bounds from JAILBREAK-RESEARCH |
| "gzimbric HV porting evidence tooling (MIT, 11.60 validated)", "soniciso1 S3 writeup (patched 14.10 reported)" with no URLs ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md)) | No source link in the document; the Sonic-Iso URL exists only in ELNINO-DEEP-DIVE's list ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md)) | add primary URLs or mark inventory-unverified |
| ElKerninoStuff/FPKG "on 14.40" in present tense ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md), [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md)) | Porter-tested 0.1.3 on Slim 14.40; current 0.1.5 rest-mode fix verified on 14.42 and "generalized to 14.40 by code location", 14.20 unverified ([BASELINE-14.40.md](BASELINE-14.40.md), [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md), <https://github.com/Fenix46/kstuff-ng-14.23/releases>) | version-pin every FPKG claim; current-version 14.40 status is generalized, not tested |
| Official kstuff-ng "experimental 14.xx profiles 14.10–14.23" ([BASELINE-14.40.md](BASELINE-14.40.md)) | Profiles exist on main; hardware-verified 14.10 only, FPKG mount/launch still to test ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md), <https://github.com/EchoStretch/kstuff-ng>) | "profiles present; hardware-verified 14.10 only" |
| "HV does not return kernel #DB on 14.xx" as a range fact ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md), [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md)) | Premise of the kstuff no-TF design, sourced to the fork/official README, not a per-firmware measurement series incl. 14.40 ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md), <https://github.com/Fenix46/kstuff-ng-14.23/releases>) | "per kstuff design premise on 14.xx; not independently measured per firmware" |
| Stale-GPU-PTE / info-leak "working 13.60–14.42" continuous range ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)) | Wiki working-range statement plus discrete ElNino firmware list; intermediate firmwares not individually evidenced in corpus ([BASELINE-14.40.md](BASELINE-14.40.md), <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>) | "wiki-stated working range; corpus-evidenced points are the discrete listed firmwares" |
| "14.40 shares kernel layout with 14.23" ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md), [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md)) | Single porter report, "reportedly"; calibration partly 14.20 placeholders the author states unread ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md), <https://sidharthify.tech/blogs/blog-25-12-26/>) | researcher claim, single-source (§5) |
| Slim/Phat/Pro "13.60 Linux reproduced upstream" as a model-wide row ([BASELINE-14.40.md](BASELINE-14.40.md)) | Selected firmwares/models upstream, per-unit variants documented ([PREREQUISITES.md](PREREQUISITES.md), [TESTING-MATRIX.md](TESTING-MATRIX.md), <https://github.com/ps5-linux/ps5-linux-loader>) | "reproduced upstream on selected 13.60 units; contrast only" |

## 5. Confirmed vs researcher claims vs hypotheses

Audit categories (deliberately not the corpus's conflicting E
tiers): **Confirmed** = the primary artefact/listing itself is the
evidence; **Researcher claim** = a named author/porter/community
report, not independently replicated at the exact scope;
**Hypothesis** = inference, carry-over, or untested surface.

### Confirmed (artefact-level)

- ps5-linux-loader lists selected firmwares to 13.60, answers "No"
  for ≥14.00, and states downgrading is impossible
  ([PREREQUISITES.md](PREREQUISITES.md),
  <https://github.com/ps5-linux/ps5-linux-loader>).
- ElNino's README lists 14.40 among supported firmwares, with no
  hardware-model matrix and no releases/tags
  ([BASELINE-14.40.md](BASELINE-14.40.md),
  <https://github.com/BreadJS/elnino>).
- Official kstuff-ng releases declare support to 13.60; 14.xx work
  is experimental main-branch profiles
  ([JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
  <https://github.com/EchoStretch/kstuff-ng/releases>).
- The PSDevWiki serial table marks 14.20–14.42 Hypervisor ❌ /
  Linux ❌ and 14.00–14.10 Hypervisor ✅ / Linux ❌ — confirmed as
  table content, not as ground truth about the HV
  ([PREREQUISITES.md](PREREQUISITES.md),
  <https://www.psdevwiki.com/ps5/Serial_Number_guide>).
- Byepervisor-Reborn is public code for the ≤13.60 HV class
  ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
  <https://github.com/PS5Dev/Byepervisor-Reborn>).

### Researcher claims (single-source or unreplicated at scope)

- Porter end-to-end Slim 14.40 run: uid/gid 0, security-flag
  patching, GPU DMA write, RWX jitshm, elfldr/Payload Manager,
  photo — strongest 14.40 evidence in the corpus, still one
  retail unit, SKU/revision and success denominator unpublished
  ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
  [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
  <https://sidharthify.tech/blogs/blog-25-12-26/>).
- Independent 14.40 success report(s) with model unstated — supports
  "works on 14.40 somewhere", not Slim replication
  ([BASELINE-14.40.md](BASELINE-14.40.md),
  <https://github.com/BreadJS/elnino/issues/65>).
- ElKerninoStuff 0.1.3 FPKG on Slim 14.40 (porter-tested);
  0.1.5-on-14.40 is a code-location generalization
  ([BASELINE-14.40.md](BASELINE-14.40.md),
  [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md),
  <https://github.com/Fenix46/kstuff-ng-14.23/releases>).
- The specific 14.10 `startup_mp`/NPT fix (Sonic-Iso) and the
  wiki's hedged "seems patched on 14.00 or 14.10, because NPT no
  longer map HV physical memory"
  ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
  [PREREQUISITES.md](PREREQUISITES.md),
  <https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>,
  <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>).
- 14.40/14.23 shared kernel layout, WebKit offsets moved, measured
  via probes on the porter's Slim ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
  <https://sidharthify.tech/blogs/blog-25-12-26/>).
- Community reproductions at other scopes (Slim Digital/Pro 14.23,
  model-unstated 14.42 with workaround) — not widenable to Slim
  14.40 ([BASELINE-14.40.md](BASELINE-14.40.md)).

### Hypotheses (labelled, or should be)

- Any private/undisclosed HV bug on 14.xx; PSP, Zen 2 side-channel,
  external-DMA/IOMMU, and DevKit routes to HV privilege on retail
  14.40 — plausible surfaces, no public 14.40 demonstration
  ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
  [ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
  <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>).
- Resume-handoff, E820/ACPI, kernel patch set, and driver
  carry-over from ≤13.60 to 14.40 ([MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md),
  [TESTING-MATRIX.md](TESTING-MATRIX.md),
  <https://github.com/ps5-linux/ps5-linux-loader>).
- Usermode-XOM disable via guest-PTE edits on Slim 14.40
  specifically (documented generally, recorded
  `documented-unverified` in the matrix — correct handling)
  ([KERNEL-BOUNDARY-14.40.md](KERNEL-BOUNDARY-14.40.md),
  <https://www.psdevwiki.com/ps5/XOM>).
- Kernel-text control as a distinct dependency stage between HV
  crossing and handoff (labelled inference in the source)
  ([FEASIBILITY-14.40.md](FEASIBILITY-14.40.md)).
- The 14.00–14.10 Hypervisor ✅ cell being a private claim or a
  stale table ([FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
  <https://www.psdevwiki.com/ps5/Serial_Number_guide>).
- Reliability/success-rate expectations for ElNino on a specific
  Slim 1TB unit — explicitly unknown, any percentage is
  speculation ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
  [FEASIBILITY-14.40.md](FEASIBILITY-14.40.md)).

## 6. Three unresolved questions for Slim 14.40, with safe off-console work

### Q1. Where exactly did the known HV class die — 14.00, 14.10, or 14.20 — and was 14.00–14.10 Hypervisor ✅ ever real?

This matters beyond tidiness: if a distinct HV capability existed
at 14.00–14.10, the "patched before 14.40" story is incomplete in
a way that changes what a future disclosure would mean
([PREREQUISITES.md](PREREQUISITES.md),
[FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
<https://www.psdevwiki.com/ps5/Serial_Number_guide>).
**Safe analysis (no console):** reconstruct a primary-source
timeline from public metadata only — PSDevWiki revision history
for Vulnerabilities/Serial/Exploit-Chains (when each cell/hedge
appeared and what edit summary accompanied it), Byepervisor-Reborn
and ps5-linux-loader commit/release metadata around 13.60–14.20,
and the Sonic-Iso writeup's stated fix — with a pre-registered
decision table (which observation would favour 14.00 vs 14.10 vs
stale-table) written before looking
(<https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>,
<https://github.com/PS5Dev/Byepervisor-Reborn>,
<https://github.com/ps5-linux/ps5-linux-loader>,
<https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>).

### Q2. How reliable is ElNino on Slim 14.40, across which SKUs/revisions — and what exactly has been independently replicated?

The corpus's strongest claim rests on one porter unit plus
model-unstated reports, with no attempt/success denominator; every
downstream homebrew expectation inherits that unknown
([BASELINE-14.40.md](BASELINE-14.40.md),
[ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
<https://sidharthify.tech/blogs/blog-25-12-26/>).
**Safe analysis (no console, nothing run):** build an evidence
registry from public reports only (upstream issues, porter
writeup, payload/kstuff release notes), coding each report's
model, firmware, stage reached, outcome, and reporter identity for
deduplication; report the denominator as *unknown* wherever
attempts are unstated, with best/worst-case bounds rather than a
point success rate; the deliverable is a scoped replication table
(exact model × firmware × stage), not a reliability percentage
(<https://github.com/BreadJS/elnino/issues/65>,
<https://github.com/BreadJS/elnino>,
<https://github.com/Fenix46/kstuff-ng-14.23/releases>).

### Q3. Is the data-only ceiling complete for 14.40 — i.e. is there any documented path from kernel data R/W + payloads to kernel-text/HV control, or is every proposed surface evidence-free at 14.40?

This is the corpus's load-bearing negative claim; its strength
depends on the completeness of the surface enumeration, not on
any single source ([KERNEL-BOUNDARY-14.40.md](KERNEL-BOUNDARY-14.40.md),
[CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
<https://www.psdevwiki.com/ps5/XOM>).
**Safe analysis (no console):** formalise the boundary as an
abstract state machine / claim graph from the public documents
(usermode → kernel data → payloads, with HV crossing, kernel-text,
IOMMU, PSP and side-channel surfaces as explicit nodes), property-
test that no path reaches HV/Linux without an HV-crossing evidence
token, and require every surface node to carry a primary-source
14.40 evidence token or be labelled evidence-free; the
falsification criterion is pre-stated — a primary HV/VMCB/
kernel-text demonstration explicitly on Slim 14.40 — so a future
disclosure slots into the model instead of restarting the debate
([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
[FEASIBILITY-14.40.md](FEASIBILITY-14.40.md),
<https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>).

## 7. Mechanical audit tool

[`tools/research-corpus/audit_claims.py`](../../tools/research-corpus/audit_claims.py)
(new, with tests in
[`tests/test_audit_claims.py`](../../tools/research-corpus/tests/test_audit_claims.py))
flags candidate contradictions and unsupported compatibility
assertions over indexer output: negated-verified, verified-with-
hedge, mixed-tier lines, polarity conflicts (same
capability+firmware asserted positively and negatively),
unsupported-compat, range-widening, heading/requirement claims,
verified-without-firmware, documents without sources, stale
corpus self-counts, E-tier definition conflicts, confidence
without citation, source-list lines counted as claims, and exact
duplicates ([`audit_claims.py`](../../tools/research-corpus/audit_claims.py)).

Over the 12 tracked documents it reports **117 findings**:
heading_or_requirement 37, verified_no_firmware 11,
range_widening 10, unsupported_compat 9, polarity_conflict 8,
verified_with_hedge 8, doc_without_sources 4,
confidence_no_basis 4, negated_verified 4, stale_corpus_count 3,
source_list_claim 3, tier_definition_conflict 2, duplicate_claim 1
([`audit_claims.py`](../../tools/research-corpus/audit_claims.py)).

Findings are candidates, not verdicts: manual review shows the 8
polarity conflicts are scope artefacts (negation attaching to a
different clause/firmware on the same line, e.g. "No credible
documented path *from* kernel R/W" counted against kernel R/W),
which is itself the audit point — line-level polarity cannot
assign scope, so neither can the indexer
([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
[JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
The genuinely actionable mechanical catches are the stale
self-count, the E3 definition conflict, the negated-verified
lines, and the unsupported-compat/range lines itemised in §4
([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
[ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
[CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md)).

## 8. Recommendations (in order)

1. Adopt one E-tier definition corpus-wide, restate the two
   conflicting gradings, and replace "below E0"/"E0" for HV absence
   with "no claim; absence verified in checked sources as of
   2026-12-26" ([ELNINO-DEEP-DIVE.md](ELNINO-DEEP-DIVE.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
2. Restore one "Verified" definition (primary source checked for
   that document); relabel MISSING-CAPABILITIES rows that rely on
   cross-references ([MISSING-CAPABILITIES.md](MISSING-CAPABILITIES.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
3. Correct or date-stamp the corpus self-count with its command
   and commit; re-run `audit_claims.py` whenever documents change
   ([ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
   [`audit_claims.py`](../../tools/research-corpus/audit_claims.py)).
4. Apply the §4 narrower wordings (version-pin FPKG, discrete
   points instead of continuous ranges, listing vs tested ceiling)
   ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
   [JAILBREAK-RESEARCH.md](JAILBREAK-RESEARCH.md)).
5. Add the missing primary URLs (Sonic-Iso in
   CAPABILITY-FEASIBILITY; inventory items in
   ORIGINAL-RESEARCH-PLAN) and pin moving-main sources by commit
   where a claim depends on exact wording, as BASELINE and
   JAILBREAK-RESEARCH already do for ElNino/loader
   ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md),
   [ORIGINAL-RESEARCH-PLAN.md](ORIGINAL-RESEARCH-PLAN.md),
   [BASELINE-14.40.md](BASELINE-14.40.md),
   <https://github.com/BreadJS/elnino>).
6. Drop or label uncalibrated confidence percentages
   ([CAPABILITY-FEASIBILITY-14.40.md](CAPABILITY-FEASIBILITY-14.40.md)).
7. Never quote indexer tier/count output as evidence; quote the
   scoped claim and its primary source
   ([`tools/research-corpus/README.md`](../../tools/research-corpus/README.md)).

## Primary sources referenced

- <https://github.com/BreadJS/elnino>
- <https://sidharthify.tech/blogs/blog-25-12-26/>
- <https://github.com/BreadJS/elnino/issues/65>
- <https://github.com/ps5-linux/ps5-linux-loader>
- <https://github.com/PS5Dev/Byepervisor-Reborn>
- <https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>
- <https://github.com/EchoStretch/kstuff-ng>
- <https://github.com/EchoStretch/kstuff-ng/releases>
- <https://github.com/Fenix46/kstuff-ng-14.23/releases>
- <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities>
- <https://www.psdevwiki.com/ps5/Serial_Number_guide>
- <https://www.psdevwiki.com/ps5/Exploit_Chains>
- <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
- <https://www.psdevwiki.com/ps5/XOM>
