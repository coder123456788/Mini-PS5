# Assumptions, Unknowns and Research Directions — 14.40

Model is not proof no vulnerability exists. Theory labelled. PS4 results are not PS5 evidence.

## Part 1 Unsupported claims audit + contradictions
# Lane A — Unsupported firmware-compatibility claims audit

Repo: `/tmp/mini-ps5` at `04bec13` (read-only). Sources read in full:
`docs/ps5/RESEARCH-QUALITY-AUDIT.md` (§4 = the 10 claims, §3/§5 context)
and `docs/ps5/PATCH-BOUNDARY-TIMELINE.md`. Exact claim wording verified
by grep against the originating documents. Primary sources spot-checked
live 2026-12-26 via browser.open/search (ElNino, ps5-linux-loader,
EchoStretch/kstuff-ng, Fenix46 releases, Byepervisor-Reborn, porter
blog, Sonic-Iso writeup; Kraken + gzimbric via search). PSDevWiki
direct fetch returned 403 — wiki claims below rest on the corpus's
recorded quotations, not a fresh live read; that gap is flagged where
it matters. Documentation audit only; no exploit development, no
capability upgraded.

**Verdict up front:** all 10 §4 rows are correctly flagged. None is
false in substance; every one asserts a range, ceiling, present tense,
or model scope wider than the test evidence behind it. Two rows (3, 4)
each bundle two sub-claims. Live primary checks confirm the audit's
evidence column in every case, and add two nuances (§11): ElKerninoStuff
0.1.4 now claims "14.00–14.42 listed as tested" (still no model/per-fw
breakdown), and the gzimbric primary repo is findable, so row 4 is
fixable by linking rather than deleting.

## The 10 claims

### 1. Kernel data R/W "through 14.42"
- **Exact claim:** "GPU DMA / stale GPU PTE: kernel data R/W through
  14.42." — `CAPABILITY-FEASIBILITY-14.40.md:71`, under heading
  "Demonstrated on/including 14.40".
- **Source link:** none on the line. Nearest primaries:
  <https://sidharthify.tech/blogs/blog-25-12-26/> (porter, Slim 14.40),
  <https://github.com/BreadJS/elnino> (firmware listing incl. 14.42),
  PSDevWiki Vulnerabilities (GPU DMA unpatched as of 12.00 per corpus;
  14.40 "not individually stated").
- **Missing evidence:** any porter/author test at 14.42 (corpus:
  14.42 entry intermittent, porter explicitly did not test it); any
  per-firmware demonstration between the discrete listed points;
  model scope for 14.42 (community report is model-unstated).
  "Through" implies a continuous, demonstrated range; evidence is
  one Slim 14.40 end-to-end run + a listing.
- **Narrower wording:** "Kernel data R/W porter-verified on retail
  Slim 14.40; ElNino lists/profiles up to 14.42, not porter-tested
  there; intermediate firmwares evidenced only as discrete listings."

### 2. "Public kernel ceiling 14.42"
- **Exact claim:** "public kernel ceiling 14.42 (ElNino GPL-3.0, incl
  14.40)" — `ORIGINAL-RESEARCH-PLAN.md:77`.
- **Source link:** none in that document. Primary:
  <https://github.com/BreadJS/elnino> — live check confirms README
  table marks 14.00/14.10/14.20/14.22/14.23/14.40/14.42 all
  "🟢 Supported", firmware-only, **no model matrix, 0 releases/tags**.
- **Missing evidence:** tested ceiling. "Ceiling" reads as highest
  firmware where it works; the artefact only proves highest firmware
  *listed*. Porter-tested Slim ceiling is 14.40; 14.42 rests on
  listing + model-unstated community report with workaround.
- **Narrower wording:** "Highest listed firmware 14.42 (ElNino,
  GPL-3.0); highest porter-tested Slim firmware 14.40."

### 3a. "Kraken 14.00-14.10 alpha"
- **Exact claim:** `ORIGINAL-RESEARCH-PLAN.md:81`.
- **Source link:** none there; corpus source
  <https://github.com/MotoSquid/PS5-Kraken-Jailbreak>. Live search
  confirms the gap in the project's own words: Inkjet 1.1-alpha
  release — "14.10 still has the existing probe path, but these
  package builds are validated on **14.00 only**"; "14.10 package
  validation is still pending"
  (<https://github.com/MotoSquid/PS5-Kraken-Jailbreak/releases>).
  README headline still says "14.00–14.10 jailbreak" — the wide range
  is upstream's own, which is exactly why the corpus must not repeat
  it unqualified.
- **Missing evidence:** retail validation of the 14.10 package stack.
- **Narrower wording:** "Kraken alpha: retail-validated 14.00 only;
  14.10 probe path present, package stack unvalidated."

### 3b. "Relapse kernel 7.00-13.60"
- **Exact claim:** `ORIGINAL-RESEARCH-PLAN.md:80-81`.
- **Source link:** none there; corpus source PSDevWiki Vulnerabilities
  via `JAILBREAK-RESEARCH.md:119`: "?5.00?–13.60; maybe patched since
  14.00", tier "Verified with hedge". (Wiki not live-verifiable this
  run — 403.)
- **Missing evidence:** lower bound (wiki's own `?` dropped in the
  plan's version, and 7.00 substituted for ?5.00? without a source);
  patch firmware is hedged ("maybe"), stated flat in the range.
- **Narrower wording:** "Relapse kernel bugs ?5.00?–13.60 (lower bound
  uncertain), maybe patched since 14.00 [wiki hedge]."

### 4a. "gzimbric HV porting evidence tooling (MIT, 11.60 validated)"
- **Exact claim:** `ORIGINAL-RESEARCH-PLAN.md:79`, no URL.
- **Source link:** missing in corpus; primary now located:
  <https://github.com/gzimbric/ps5-hv-bypass-porting> — README ledger:
  "11.60 | Regular | Hardware validated"; 12.20 in progress, 9.60
  census-ready; "Original material … MIT License". So the claim is
  substantively right but uncheckable as written, and "11.60
  validated" omits the Regular/non-Pro scope the repo itself states.
- **Missing evidence:** the link itself; model scope.
- **Narrower wording:** "gzimbric/ps5-hv-bypass-porting (MIT):
  11.60 Regular hardware-validated; other firmwares in progress
  <https://github.com/gzimbric/ps5-hv-bypass-porting>."

### 4b. "soniciso1 S3 writeup (patched 14.10 reported)"
- **Exact claim:** `ORIGINAL-RESEARCH-PLAN.md:80`, no URL.
- **Source link:** exists only in ELNINO-DEEP-DIVE's list:
  <https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>.
  Live read confirms PATCH-BOUNDARY-TIMELINE's finding: the writeup
  scopes hardware proof/static analysis to ≤13.60 (13.60 "static-only",
  10.00 binary not portable) and **does not state a 14.10 patch**.
  The 14.10 attribution rests on secondary reporting (ONE Jailbreak)
  of deleted-account posts.
- **Missing evidence:** any retrievable primary statement of the
  14.10 fix; as written, "(patched 14.10 reported)" invites citation
  of the writeup for a claim it doesn't make.
- **Narrower wording:** "soniciso1 S3 writeup (mechanism, ≤13.60
  scope) <URL>; 14.10 fix attributed to his later posts via secondary
  reporting only — see PATCH-BOUNDARY-TIMELINE."

### 5. ElKerninoStuff/FPKG "on 14.40" (present tense, unversioned)
- **Exact claims:** "kstuff/FPKG on 14.40 | E2–E3 experimental |
  ElKerninoStuff tested by porter" (`ELNINO-DEEP-DIVE.md:45`);
  "FPKG/homebrew signature bypass … porter tested on Slim 14.40"
  (`FEASIBILITY-14.40.md:53`).
- **Source link:** <https://github.com/Fenix46/kstuff-ng-14.23/releases>.
  Live check: 0.1.3 added 14.40/14.42 profiles (porter-tested 0.1.3
  on Slim 14.40 per corpus); **0.1.5** rest-mode fix "Fixed on 14.42
  … Generalized that same fix to every other supported firmware
  (…14.40) … by locating [the function] in each firmware's own kernel
  ELF … 14.20 … flagged as unverified." New nuance: **0.1.4** notes
  claim "14.00–14.42 listed as tested" for the race-spin optimisation,
  per the PR author's measurements on "a retail PS5" — no model, no
  per-firmware breakdown, so it does not close the Slim-14.40
  current-version gap.
- **Missing evidence:** current-version (0.1.5) test on Slim 14.40;
  14.20 verification (self-flagged unverified upstream).
- **Narrower wording:** version-pin every instance: "ElKerninoStuff
  0.1.3 FPKG porter-tested on Slim 14.40; 0.1.5's 14.40 status is a
  code-location generalization of a 14.42-verified fix, not a 14.40
  test."

### 6. Official kstuff-ng "experimental 14.xx profiles 14.10–14.23"
- **Exact claim:** "(experimental 14.xx profiles 14.10–14.23 only, no
  14.40/14.42)" — `BASELINE-14.40.md:37`.
- **Source link:** <https://github.com/EchoStretch/kstuff-ng>. Live
  README is admirably explicit and confirms the audit: profiles
  14.10/14.20/14.22/14.23 enabled by `FPKG_FW_14_PLUS`; "it is not a
  claim of released or console-tested compatibility"; 14.22 "has not
  been hardware-verified"; "Hardware-verified on a retail PS5 on
  firmware 14.10 … actual FPKG mount/launch testing is still
  required"; v1.05 release range 1.00–13.60.
- **Missing evidence:** hardware verification for 14.20/14.22/14.23;
  FPKG mount/launch even on 14.10. The corpus line is accurate about
  profile *existence* but quotable as profile *support*.
- **Narrower wording:** "Official kstuff-ng: 14.xx profiles present
  on main (14.10/14.20/14.22/14.23, no 14.40/14.42); hardware-verified
  14.10 only, FPKG mount/launch still to test; releases end at 13.60."

### 7. "HV does not return kernel #DB on 14.xx" as range fact
- **Exact claims:** "HV no longer returns kernel #DB on 14.xx"
  (`CAPABILITY-FEASIBILITY-14.40.md:74`); "hypervisor does not return
  kernel `#DB`, forcing no-TF workarounds" (`BASELINE-14.40.md:41`);
  same in `FEASIBILITY-14.40.md:95`.
- **Source link:** <https://github.com/EchoStretch/kstuff-ng> README:
  "On 14.xx the hypervisor does not return a kernel-mode `#DB`, so
  the normal debug-register / single-step paths cannot complete."
  That is a design premise stated range-wide by the implementers,
  with hardware verification documented for 14.10 only (row 6).
- **Missing evidence:** per-firmware measurement series, incl. an
  explicit 14.40 observation; the corpus elsewhere uses this as
  *evidence HV still enforces on 14.40*, which is one inferential
  step beyond the premise.
- **Narrower wording:** "Per kstuff-ng's stated 14.xx design premise,
  HV does not return kernel-mode #DB (hardware-verified context:
  14.10); not independently measured per firmware, incl. 14.40."

### 8. Stale-GPU-PTE / info-leak "working 13.60–14.42" continuous range
- **Exact claims:** "Stale GPU page-table-entry kernel read/write …
  working stated 13.60–14.42; not patched as of 14.42" and the
  info-leak twin — `JAILBREAK-RESEARCH.md:116-117`, tier "Verified".
- **Source link:** PSDevWiki Vulnerabilities [4] (not live-checkable
  this run, 403) + ElNino discrete list
  <https://github.com/BreadJS/elnino> (14.00, 14.10, 14.20, 14.22,
  14.23, 14.40, 14.42 — discrete points, gaps at e.g. 13.61–13.99,
  14.01–14.09 etc. unevidenced in corpus). Heading range is even
  wider ("?1.00?–14.42") with the wiki's own `?`.
- **Missing evidence:** individual demonstration at intermediate
  firmwares; mechanism for the info-leak (wiki: "To be documented" —
  corpus correctly flags this, but the "Verified" tier on the same
  row invites over-reading).
- **Narrower wording:** "Wiki-stated working range 13.60–14.42
  (heading ?1.00?–14.42); corpus-evidenced points are the discrete
  ElNino-listed firmwares plus porter-verified Slim 14.40."

### 9. "14.40 shares kernel layout with 14.23"
- **Exact claims:** "14.40 reportedly shares kernel layout with 14.23
  while WebKit offsets moved" (`ELNINO-DEEP-DIVE.md:30` — note this
  one *does* carry "reportedly"); "layout shared with 14.23, WebKit
  layout moved" (`FEASIBILITY-14.40.md:33`, hedge dropped).
- **Source link:** <https://sidharthify.tech/blogs/blog-25-12-26/>.
  Live read: porter states it three times ("The kernel side happened
  to be shared with 14.23"; "The kernel is shared with 14.23, and
  `libkernel_web` keeps its offsets"; offsets file comment "The
  kernel is shared with 14.23"). Single author, one retail Slim,
  probes on-device, some calibration placeholders labelled; no
  independent kernel diff published.
- **Missing evidence:** independent replication / published diff;
  definition of "layout" scope (which structures/offsets, all or
  those the chain touches).
- **Narrower wording:** "Porter-reported (single source, one Slim):
  kernel layout/offsets needed by the chain shared 14.23→14.40,
  WebKit offsets moved; not independently diffed." Keep "reportedly"
  in every restatement.

### 10. Slim/Phat/Pro "13.60 Linux reproduced upstream" (model-wide row)
- **Exact claim:** "| Slim/Phat/Pro 13.60 Linux | Reproduced upstream
  (contrast only) | Selected firmwares; downgrade impossible |"
  — `BASELINE-14.40.md` §2 table.
- **Source link:** <https://github.com/ps5-linux/ps5-linux-loader>.
  Live README: headline "Phat, Slim and Pro … 3.00-13.60", but the
  actual list is *selected* firmwares — Phat/Slim discrete list
  ending 13.00/13.20/13.40/13.42/13.60, Pro only 11.00–13.60, plus a
  separate "viola" GPU-uCode variant row (13.00/13.20/13.60);
  "Obviously you cannot downgrade"; FAQ "Will higher >=14.00
  firmwares be supported? A: No."
- **Missing evidence:** per-model/per-unit universality at 13.60
  (variant rows show it isn't uniform); the row's own "Selected
  firmwares" caveat is in the evidence column, not the claim column,
  so the claim cell alone overstates.
- **Narrower wording:** "Linux reproduced upstream on selected 13.60
  Phat/Slim/Pro units (selected-firmware list, variant caveats);
  contrast only — no 14.40 implication."

## Contradictions: 14.10 fix vs 14.20 closure vs 14.40 compatibility

These three numbers only contradict if read as answers to one
question. PATCH-BOUNDARY-TIMELINE's separation is correct and
live-checks support it:

1. **14.10 = first firmware with the named HV fix** (root-0 NPT no
   longer maps HV physical memory). Evidence quality is the weak
   point: the mechanism claim is specific and falsifiable, and the
   correction sequence (Jordy 2026-10-02 "not patched in 14.10" →
   Sonic-Iso 2026-10-05 correction) is coherent — but the primary
   post is deleted, the retrievable Sonic-Iso writeup (live-read)
   scopes to ≤13.60 and never states the 14.10 patch, and PSDevWiki
   hedges "seems patched on 14.00 or 14.10" while its Serial guide
   marks 14.00–14.10 Hypervisor ✅. Medium-high confidence is the
   honest cap; CAPABILITY-FEASIBILITY's "resolved … medium-high"
   vs FEASIBILITY/JAILBREAK-RESEARCH/PREREQUISITES keeping it
   "unpinned/unreconciled" at medium is a real internal drift
   (audit §3.1.5) — the timeline doc now supersedes both and the
   older docs should point to it rather than restate confidence.
2. **14.20 = closure of other layers, not this bug.** A53/FPKG
   method, a BD-JB entry, WebKit/kernel items patched at 14.20;
   capability tables flip Hypervisor to ❌ from 14.20. No audited
   primary ties 14.20 to the root-0 NPT change. "HV patched in
   14.2X" (which CAPABILITY-FEASIBILITY asserts "conflates the
   verified 14.20 A53/FPKG patch" — itself uncited on that line) is
   layer conflation. The Serial-table ✅ for 14.10 remains the one
   genuinely unresolved cell: stale table, grouped range, or private
   claim — no source distinguishes, and it directly contradicts the
   14.10-fix conclusion, so it must stay flagged, not silently
   weighted away.
3. **14.00 = present-in-principle, never demonstrated.**
   Byepervisor-Reborn live README: fully supported 13.60/13.20,
   13.00 untested, "With modifications, it could work on 14.00 as
   well, but this is not provided here". Loader FAQ "≥14.00: No" and
   Exploit Chains "NA on 14.00+" are support/availability predicates,
   not patch dates — no contradiction with mechanism presence.
4. **14.40 compatibility is untouched by all of the above.** Under
   the earliest (14.00), middle (14.10), or latest (14.20) reading,
   the known HV class is closed before 14.40; loader support ends at
   selected ≤13.60 with an explicit ≥14.00 "No". What *is* compatible
   with 14.40 is the separate kernel-data layer (ElNino entry/kernel
   R/W/payloads porter-verified on Slim 14.40; community FPKG
   experimental) — and rows 1, 2, 5, 8, 9 above are precisely where
   corpus wording lets that kernel-layer compatibility bleed wider
   (to 14.42, to current versions, to continuous ranges) than the
   evidence. The fix is scoping, not retraction: no narrower wording
   above changes the 14.40 verdict in either direction.

## Residual gaps / notes for parent

- PSDevWiki was not live-verifiable this run (403 on direct fetch);
  rows 3b and 8 and the Serial-table ✅ rest on corpus quotations.
  A wiki revision-history check remains the open item the audit's Q1
  already identifies.
- ElKerninoStuff 0.1.4's "14.00–14.42 listed as tested" is newer than
  the audit's evidence column; worth a corpus note so row 5's fix
  isn't read as "never tested past 0.1.3" — it still lacks model/
  per-fw scope, so the narrower wording stands.
- Row 4a is now linkable (gzimbric primary found); row 4b's fix is
  linking + separating the writeup from the 14.10 attribution.
- No file in the repo was modified; this report is `/tmp/laneA.md`.

## Part 2 Assumptions, unknowns, directions
# Lane B — Unresolved security assumptions: kernel data R/W → higher privilege (PS5 Slim 14.40)

Base: `/tmp/mini-ps5` @ `04bec13`, read-only. Sources read:
`docs/ps5/KERNEL-BOUNDARY-14.40.md`,
`docs/ps5/CAPABILITY-FEASIBILITY-14.40.md`,
`docs/ps5/ORIGINAL-RESEARCH-PLAN.md`, plus the public pages those
docs cite (PSDevWiki XOM; PS5Dev/Byepervisor-Reborn README;
ps5-linux/ps5-linux-loader README, re-checked 2026-12-26).

Scope: research analysis only. No invented vulnerability, no exploit
or PoC development, no console experiment. Everything not directly
evidenced is labelled **Theory**.

## Verdict in one line

Verified kernel **data** R/W + userland payload execution on Slim
14.40 sits below an intact hypervisor boundary (nested paging,
kernel XOM/xotext, CR/MSR intercepts, HV-owned IOMMU); no public
documented path crosses it, and the open questions are about the
*completeness* of that boundary, not about a known hole in it.

Labels used below: **Demonstrated** (public, exact scope stated),
**Documented-unverified** (public claim, not verified for Slim
14.40 by this project), **Theory** (plausible surface, no public
demonstration), **Ruled out publicly** (contradicted/patched in
public sources for 14.40 — not proof of impossibility).

---

## 1. Strongest unresolved security assumptions

These are the load-bearing assumptions that must *all* hold for
"kernel data R/W cannot reach higher privilege" to be true. Ranked
by how much of the verdict collapses if the assumption fails.

### A1. Nested paging is complete and alias-free at all times
- **Assumption:** HV-owned NPT is the ultimate authority on physical
  permissions for every core, in every power state, with no window
  or alias mapping that exposes HV memory, VMCBs, or writable
  kernel .text to the guest.
- **Evidence for:** SpecterDev (hardwear.io 2023) and PSDevWiki
  describe NPT + GMET + CR/MSR filtering as the enforcement design;
  outcome evidence on 14.40 is that kstuff-class layers work
  *around* enforcement rather than removing it, and no public claim
  crosses it (KERNEL-BOUNDARY §2).
- **Why unresolved:** the one modern demonstrated crossing
  (Byepervisor-Reborn, 13.20/13.60) was exactly a failure of this
  assumption during S3-resume AP launch — an insecure root-0 NPT
  mapping HV physical memory. The named fix (root-0 NPT no longer
  maps HV memory, reported on 14.10) is a point fix to a known
  window; whether the fix is *class-wide* across all resume/AP
  transitions is not publicly documented. **Theory:** sibling
  transitions could differ; no public evidence they do.
- **Falsifier:** primary-source demonstration on exact Slim 14.40 of
  HV/VMCB R/W, NPT modification, or kernel .text plaintext/write.

### A2. The kernel→HV interface validates everything the guest controls
- **Assumption:** every hypercall, intercept path, and shared-memory
  structure reachable from a fully compromised guest kernel
  validates arguments, lengths, and state, with no TOCTOU or
  type-confusion gap (IOMMU/SELF/CPUID/VM-closure surfaces named in
  ORIGINAL-RESEARCH-PLAN).
- **Evidence for:** absence of any public modern demonstration;
  historical shared-state bugs (original Byepervisor, ≤2.70) date
  from when the HV was in-kernel and are patched.
- **Why unresolved:** this is an absence-of-evidence assumption.
  Detailed HV documentation covers firmware ≤2.70; the later,
  separately-loaded HV is extrapolated by design inference
  (KERNEL-BOUNDARY §2 caveat). The attacker model here is unusually
  strong — arbitrary kernel data R/W means all guest-side inputs to
  the HV are attacker-controlled — so the validation surface is
  fully exposed, yet publicly unaudited for 14.40.
- **Falsifier:** a disclosed HV bug in this class covering 14.xx.

### A3. CR/MSR/VMCB filtering is consistent across cores and time
- **Assumption:** intercepts on WP/SMAP/SMEP/EFER and related
  controls cannot be desynchronised between the 16 threads, across
  suspend/resume, or via debug/exception paths.
- **Evidence for:** design description in public sources; no public
  bypass on 14.40.
- **Why unresolved:** the boundary demonstrably *changes* between
  firmware lines — on 14.xx the HV no longer returns kernel #DB
  (kstuff no-TF adaptation). A changing intercept surface means
  per-firmware behaviour is inferred, not documented, for 14.40.
  **Theory:** inconsistency classes are plausible in general
  hypervisor engineering; none is evidenced here.

### A4. IOMMU/device isolation covers every DMA-capable device
- **Assumption:** no internal or external device can DMA into HV
  memory, NPT, or kernel .text; the HV-owned IOMMU mediates all
  device access.
- **Evidence for:** HV manages the IOMMU (PSDevWiki Hypervisor);
  no public PS5 external-DMA bypass demonstration.
- **Why unresolved:** a GPU DMA / stale GPU PTE primitive already
  delivers kernel **data** R/W through 14.42 — proof that at least
  one device path reaches protected guest memory when its
  translation state is stale. That does not prove external devices
  are unisolated, nor that any device can reach HV memory, but it
  makes "translation state is always coherent" an assumption with
  a demonstrated neighbouring failure. Per-device coverage on
  14.40 is publicly undocumented.

### A5. Kernel XOM's chicken-and-egg actually holds
- **Assumption:** no data-only route (alias mapping, debug/crash
  path, side channel) leaks kernel .text plaintext or HV layout
  enough to bootstrap further attack.
- **Evidence for:** PSDevWiki XOM: disabling kernel XOM "will likely
  require compromising the hypervisor or circumventing with some
  form of hardware attack, as the page tables are shadowed with
  nested paging"; SpecterDev: HV unreadable with kernel R/W,
  attackers "essentially limited to data-only attacks".
- **Why unresolved:** Zen 2 side-channel classes (Zenbleed/
  Inception/Retbleed) are real on related silicon; PSDevWiki lists
  PS5 status untested. Even a successful leak is information
  disclosure only — auxiliary to another bug, not a crossing by
  itself. EntrySign is **ruled out** as a route (needs host ring-0
  admin; a guest kernel is not that).

### A6. PSP/secure-processor boundary is independent and intact
- **Assumption:** the HV/GameOS → PSP mailbox and secure modules
  neither accept guest-controlled input that yields HV-equivalent
  control, nor share fate with the HV.
- **Evidence for:** public model treats PSP as a separate boundary;
  HV compromise ≠ PSP/key compromise publicly; the catalogued PS5
  PSP disclosure required prior HV compromise (≤2.70).
- **Why unresolved:** pAMDora (39C3) showed severe PSP flaws on a
  related desktop SoC, with the speaker explicitly *not* claiming a
  console demonstration. Silicon relevance is plausible; transfer
  to PS5 Slim 14.40 is **Theory**, unproven either way.

### A7. The 14.00/14.10/14.20 patch story is complete, with no variant
- **Assumption:** the Reborn S3-resume bug and its variants are dead
  on 14.40 on all models (Slim/Pro HV placement differs — Pro maps
  HV in a different physical range per Byepervisor-Reborn README).
- **Evidence for:** every account places the patch at or before
  14.20; PSDevWiki chains table "NA on 14.00+"; loader FAQ answers
  "No" for ≥14.00 and lists support only to 13.60.
- **Why unresolved:** sources conflict on the exact point (repo:
  14.00 "could work with modifications, not provided"; Sonic-Iso:
  fixed 14.10; PSDevWiki hedges 14.00-or-14.10). For 14.40 this is
  moot for the known bug, but the conflict shows patch-boundary
  knowledge is reconstructed, not authoritative — relevant when
  judging future "variant" claims.

### A8. The starting primitive is exactly as scoped
- **Assumption:** ElNino-class capability on Slim 14.40 is kernel
  data R/W + credential/flag patching + userland ELF payloads —
  no more (no text access), and reliably so.
- **Evidence for:** porter end-to-end report on retail Slim 14.40
  (E2); payload SDK/elfldr are userland by design.
- **Why unresolved:** success rate unknown; not independently
  verified by this project; usermode-XOM disable via guest PTE
  edits is **Documented-unverified** for 14.40 (E1). Both directions
  matter: overstating the primitive inflates feasibility;
  understating its reach (which structures are writable) could hide
  a data-only path to A2/A4 surfaces. **Theory** either way until
  better primary reporting exists.

---

## 2. Genuine unknowns vs ruled out

### Ruled out publicly for 14.40 (do not re-litigate without new primary evidence)
| Claim | Basis |
|---|---|
| Guest PTE edits disable **kernel** XOM | PSDevWiki XOM: nested paging shadows page tables; usermode XOM only |
| Kernel data R/W patches kernel .text / gives ring-0 code exec | NPT code-integrity enforcement; data-only ceiling (SpecterDev) |
| Payload execution = kernel/bare-metal execution | elfldr/SDK payloads are elevated userland processes |
| Original Byepervisor (≤2.70) applies | In-kernel HV era; patched 3.00 |
| Byepervisor-Reborn as-is applies | Demonstrated 13.20/13.60; patch ≤14.20 on every account |
| Older HV bugs (TMR 5.00, heap OOB 6.50, APIC 8.00, MP4/A53 11.60) | Patched far below 14.40 |
| kstuff/FPKG progress = HV progress | Works around enforcement; no-TF is adaptation, not escape |
| ps5-linux-loader supports 14.40 | Lists ≤13.60; FAQ "No" for ≥14.00 |
| Devkit/TestKit = HV off / retail route | 9.60 retail/devkit kernel+HV reported byte-identical |
| EntrySign from guest kernel | Requires host ring-0 admin |
| Downgrade to a supported firmware | Not possible publicly |

### Genuine unknowns (absence of evidence, not evidence of absence)
1. Whether any undisclosed/private HV bug exists on 14.40 — purely
   speculative; cannot be assigned a meaningful probability from
   public data.
2. Completeness of hypercall/intercept argument validation and
   shared-memory handling in the post-2.70 separately-loaded HV
   (A2) — the largest publicly unaudited surface.
3. Whether the 14.10 root-0 NPT fix is class-wide across all
   resume/AP/power transitions and models (A1/A7).
4. Per-device IOMMU coverage and translation-coherence guarantees
   on 14.40, given the demonstrated GPU stale-PTE data primitive
   (A4).
5. PSP mailbox exposure from a compromised guest, and transferability
   of related-SoC PSP results (A6).
6. Applicability of Zen 2 side channels on PS5, and whether any leak
   could be more than auxiliary (A5).
7. Exact patch point 14.00 vs 14.10 (moot for 14.40, matters for
   judging variant claims) and ElNino reliability/scope on Slim
   14.40 (A8).
8. Internal HV changes after 2.70 — design extrapolation to 14.40 is
   inference; only the *outcome* (no public crossing) is evidenced.

---

## 3. Three distinct plausible research directions

All three are off-console, read-only, and non-destructive. None
involves exploit construction or running payloads on the target.
Each states what would count as progress *and* what would kill it.

### Direction 1 — Kernel→HV interface inventory & boundary state-machine model
*Targets assumptions A2, A3. Distinct because it audits the
interface surface itself, not a specific historical bug.*

- **Evidence base:** hypercall/intercept/shared-state mentions across
  ps5-linux-loader and Byepervisor-Reborn public source (≤13.60
  era), kstuff-ng public material, PSDevWiki Hypervisor/
  Vulnerabilities, SpecterDev talk. ORIGINAL-RESEARCH-PLAN already
  scopes this as task 3 (abstract state machine + property tests).
- **Assumptions:** public source/docs name a representative subset
  of the real interface; invariants stated in docs (e.g. "NPT is
  HV-only") are the intended design. **Uncertainty:** coverage of
  the real 14.40 interface is unknowable from public material —
  the inventory measures *documented* surface, not total surface.
- **Safe investigation:** pin every source by commit/revision;
  extract each documented hypercall/intercept/shared structure into
  a catalogue with citation, firmware scope, and stated invariant;
  encode the boundary as an abstract Python state machine
  (states: normal, suspend, resume, AP-launch, device-active) and
  property-test that no *documented* transition violates a stated
  invariant. No console code, no probing.
- **Measurable criteria:**
  - ≥95% of catalogue entries carry a pinned primary citation and
    explicit firmware scope; remainder flagged, not guessed.
  - Every invariant in KERNEL-BOUNDARY §2 maps to ≥1 catalogue entry
    or is explicitly marked "no public source".
  - Property tests pass on the documented model; any failing
    transition is a *documentation contradiction* to resolve, not
    a claimed vulnerability.
  - Kill/park criterion: if two consecutive source sweeps add <5%
    new catalogue entries, declare the documented surface saturated
    and stop — further progress then requires a disclosure, which
    the existing HV watch already covers.

### Direction 2 — Patch-boundary & resume-lifecycle reconstruction
*Targets assumptions A1, A7. Distinct because it is historical/
forensic: is the known fix a point fix or a class fix, as far as
public evidence can tell?*

- **Evidence base:** Byepervisor-Reborn README (6.xx–13.60, 14.00
  "could work with modifications, not provided"), Sonic-Iso S3
  writeup (fix named on 14.10), PSDevWiki chains/serial tables,
  loader support list and ≥14.00 "No", kstuff 14.xx profile history
  (boundary-change marker, #DB behaviour).
- **Assumptions:** public authors' patch attributions are accurate
  for the specific bug they describe. **Uncertainty:** no primary
  Sony source exists; 14.00-vs-14.10 conflict may be unresolvable
  publicly, and "class-wide vs point fix" may remain **Theory**
  regardless of effort — the deliverable is a confidence-bounded
  timeline, not a verdict on sibling windows.
- **Safe investigation:** commit/wiki-revision archaeology only;
  build an evidence table where each timeline claim (bug present,
  fix landed, boundary changed) has a pinned primary source, model
  scope (Slim/Pro/Phat), and confidence; enumerate the documented
  power/AP transitions (cold boot, rest-mode entry/exit, AP online)
  and mark each as documented-fixed, documented-unaffected, or
  undocumented — without speculating exploitability of the last
  category.
- **Measurable criteria:**
  - 100% of timeline rows pinned to a primary source; zero rows
    sourced to secondary summary alone.
  - The 14.00/14.10/14.20 conflict either resolved with a primary
    citation or explicitly recorded as unresolvable with the
    competing claims side by side.
  - Transition table complete for all transitions named in public
    sources, each with an evidence tier; undocumented count
    reported as the headline uncertainty metric.
  - Kill criterion: if the undocumented-transition count cannot be
    reduced by public sources after the archaeology pass, record
    that as the result and park — do not fill gaps with theory
    presented as findings.

### Direction 3 — Device/DMA + PSP boundary evidence audit
*Targets assumptions A4, A6 (and A5 as a secondary check). Distinct
because it examines trust domains other than the x86 HV interface:
devices and the secure processor.*

- **Evidence base:** GPU DMA/stale-PTE kernel-data primitive through
  14.42 (CAPABILITY-FEASIBILITY), PSDevWiki Hypervisor (HV-managed
  IOMMU), catalogued ≤2.70 PSP disclosure (required prior HV
  compromise), pAMDora 39C3 material (related SoC, explicitly not a
  console demo), PSDevWiki side-channel status (untested).
- **Assumptions:** AMD SVM/IOMMU public architecture documentation
  describes the *class* of mechanism PS5 uses. **Uncertainty:**
  PS5-specific IOMMU configuration, per-device isolation, and PSP
  firmware are not public; related-silicon results transfer only
  under conditions that must be stated, not assumed. All transfer
  claims remain **Theory**.
- **Safe investigation:** literature/source audit only. Build a
  device-by-device matrix (GPU, storage, USB, network, other
  DMA-capable blocks named in public sources) recording: DMA
  capability, documented isolation mechanism, evidence tier,
  firmware scope. Separately, write explicit *transfer criteria*
  for PSP/side-channel results (same silicon revision? same
  firmware lineage? same attacker position?) and score each public
  result against them. No hardware probing, no DMA experiments.
- **Measurable criteria:**
  - Matrix covers 100% of DMA-capable devices named in the cited
    public sources; every cell is evidence-tiered or marked
    "undocumented" — the undocumented fraction is the result.
  - Each external result (pAMDora, Zenbleed-class) scored against
    pre-registered transfer criteria; a result counts as relevant
    to 14.40 only if all criteria are met with citations, otherwise
    recorded as non-transferring.
  - GPU primitive scope stated precisely (data plane, ≤14.42) with
    an explicit list of what it does *not* show (kernel text, HV
    memory, external-device isolation).
  - Kill criterion: if the matrix is majority-undocumented after
    the audit, that is the finding — the boundary is unauditable
    publicly — and the direction parks pending disclosure rather
    than escalating to experiments.

---

## Bottom line for the parent

The verdict "no public path from kernel data R/W to Linux on Slim
14.40" rests most heavily on A1 (NPT completeness, including resume
windows) and A2 (unaudited hypercall validation) — both are
absence-of-evidence assumptions with a demonstrated historical
failure in A1's class. That justifies continued *documentation*
research (Directions 1–3) and the disclosure watch; it does not
justify claiming feasibility, and none of the three directions can
manufacture a crossing — at best they shrink or precisely bound
the unknowns. Evidence that would change the verdict remains the
three items in CAPABILITY-FEASIBILITY: HV/VMCB R/W or NPT control,
kernel .text/XOM-off proof, or loader support for exact Slim 14.40,
each from a primary source.
