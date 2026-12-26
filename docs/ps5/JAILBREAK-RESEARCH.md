# PS5 Jailbreak Research — Public State vs. Linux on Slim 14.40

Status as of **26 December 2026**. Documentation-only research summary of
publicly documented vulnerabilities, security boundaries, and the gap
between the public jailbreak state and a working jailbreak-plus-Linux
chain on a retail PS5 Slim running firmware **14.40**.

This document contains **no** exploit development, deployment steps,
hosting/DNS/payload instructions, proof-of-concept code, offsets, or
step-by-step jailbreak instructions. It records architecture and
compatibility findings from primary sources only.

Related documents (read those for detail; not duplicated here):

- `../BOOT-CHAIN.md` — boot architecture, hypervisor mechanisms,
  loader handoff, and what future 14.40 support would technically need.
- `../TRIGGER-WATCH.md` — exact criteria that would change the
  "Linux unsupported on 14.40" verdict, and false-positive rules.
- `PREREQUISITES.md` — prerequisite-by-prerequisite breakdown and the
  verification record for the 14.00/14.10 hypervisor patch claim.

Firmware posture, unchanged: **preserve 14.40, never update.** The
console's firmware is untouched by this research. Nothing here claims
the console is ready to boot Linux — it is not.

## Labels

- **Verified** — stated in a primary source checked for this document
  (project repository, developer write-up, or PSDevWiki page), cited
  below with access date 2026-12-26.
- **Experimental** — marked early/alpha/experimental by its own source,
  or a recent community release without the testing depth of the
  established projects.
- **Speculation** — inference, rumour, or unreconciled reading. Recorded
  only so it is not mistaken for fact.

Conflicts between sources are flagged **unreconciled** rather than
resolved by choosing one.

## Verdict in one paragraph

**Verified.** As of 2026-12-26 a public WebKit-to-kernel jailbreak
chain (ElNino) lists firmware 14.40 as supported, and its 14.40 port
author reports end-to-end testing on a retail PS5 Slim [1][2]. That is
userland plus GameOS-kernel-level access inside PS5 OS. It is **not**
a hypervisor escape and **not** Linux support: no publicly verified
hypervisor escape covers 14.40, the known high-firmware hypervisor
vulnerability is reported patched at 14.00 or 14.10 (exact firmware
unpinned), and the primary Linux loader supports selected firmwares
only up to 13.60 and answers "No" for 14.00 and higher [3][4][5].
The chain therefore stops two *hard external* stages short of Linux
(HV escape, loader integration), with resume-handoff, per-firmware
engineering and driver revalidation behind them (see Gap analysis).
Evidence tiers: entry E2, kernel E2, HV below E0 (verified absence
in checked sources), loader explicitly against, handoff/drivers
untested on 14.40. Tiers: E0 claim, E1 primary listing, E2 retail
demonstration exact fw+model, E3 integrated release meeting
upstream support definition, E4 independent replication / own
testing matrix. Boots != supported != ready here.

## Security boundaries (architectural level)

Detail is in `../BOOT-CHAIN.md`; this is the map the vulnerability
tables below hang off. From lowest privilege boundary upward:

| Layer | Role | Boundary it enforces |
|---|---|---|
| AMD Platform Security Processor (PSP) + Secure Loader | Executes the boot ROM, cryptographic operations and key rings; loads Secure Modules; exports mailbox services to the kernel [4][6] | Root of the normal boot chain. A Linux soft-mod does not replace it. |
| Hypervisor (HV) | Custom virtual machine monitor; GameOS kernel + user mode run as its guest. Highest x86 privilege level [7] | Nested page tables / SLAT as final authority on physical mapping and permissions; execute-only kernel text (`xotext`/XOM); filtered control-register and MSR writes (incl. WP, SMAP, SMEP); GMET; IOMMU managed hypervisor-side via a small hypercall set [7] |
| GameOS kernel | Non-secure (FreeBSD-derived) kernel inside the guest | Process isolation, credentials, syscall surface. Compromise here is still *inside* the hypervisor's guest. |
| GameOS user mode | System software, browser (WebKit), BD-J, games and sandboxed apps | Per-process sandboxing; execute-only user code sections (XOM) limit what a WebKit bug yields directly [4] |

**Verified consequence** (PSDevWiki, paraphrased): without a
hypervisor bypass/compromise, an attacker is essentially limited to
"data-only" attacks in kernel and user mode; hypervisor code
execution is what allows dumping/modifying kernel `.text` and
disabling protections, and — chained with a further vulnerability —
dumping PSP memory [4]. This is why "jailbroken" and "can boot
Linux" are different claims on PS5.

**Version caveat (Verified).** The detailed hypervisor mechanism
description on PSDevWiki is scoped to the in-kernel hypervisor at
firmware ≤ 2.70; from above 2.70 the hypervisor is a separately
loaded component. The general design (virtualisation-based security,
nested paging, CR/IOMMU ownership) is not version-scoped the same
way, but exact filter lists and page-table construction on 14.40 are
not documented in the sources checked [7]. See `../BOOT-CHAIN.md`.

## Publicly documented vulnerabilities by layer

Ranges are as documented by the cited source; a heading range is not
the same as tested coverage, and differences are noted.

### User mode / entry points

| Vulnerability / chain | Documented range | Status label | Notes |
|---|---|---|---|
| WebKit use-after-free in `CSSSegmentedFontFace::fontRanges()` | Heading 7.00–14.42; tested/working stated as 14.00–14.42, untested ≤ 13.60; not patched as of 14.42 [4] | Verified (range conflict flagged below) | Entry bug behind ElNino. Disclosed 2026-11-13; PS5 implementations Dec 2026 [4] |
| ElNino chain (WebKit → kernel read/write → ELF loader / payload manager) | 14.00, 14.10, 14.20, 14.22, 14.23, 14.40, 14.42 listed supported [1] | Verified listing; **Experimental** maturity (days old, tethered/soft-mod, crash-prone reports are secondary — see below) | Repo at commit `e58691ef137a52636a1e100991cafd6851927a2f` when checked 2026-12-26 [1]. 14.40 author reports retail Slim end-to-end test [2]. No releases/tags, main-branch only. 14.42 added after; porter states he did not test 14.42 despite README credit for both [1][2]. Calibration partly 14.20 placeholders author states unread [2] |
| Blu-Point (`libSceNet` / DHCPv6 chain, network entry) | Heading ≤ 14.23; tested 4.03–14.00; "maybe patched on 14.40", patched since 14.42 [4] | Verified as documented; 14.40 status **unknown** | Exploit-chains table lists a wider row with 14.40 explicitly untested [8] — unreconciled, see Conflicts |
| BD-JB-EX (BD-J sandbox escape) | ≤ 14.42, not patched as of 14.42, but requires a kernel exploit to install [4] | Verified | Not a standalone entry to kernel; limited by kernel-exploit availability |
| BD-JB-13.42 (BD-J sandbox escape) | ≤ 13.42, patched since 13.60 [4] | Verified | Historical for 14.40 |
| BD-JB2 (BD-J path traversal) | ≤ 7.61, patched since 8.00 [4] | Verified | Historical |
| BD-JB (original, TheFloW et al.) | ≤ 4.51, patched around 5.00 [4] | Verified | Historical |
| Earlier WebKit bugs (e.g. `loadInSameDocument` UaF CVE-2022-22620 ≤ 5.50; CSSFontFaceSet 3.00–4.51) | As listed [4] | Verified | Historical entry points for low firmwares; none reaches 14.40 |
| Savedata / game entries (Lua, Ren'Py/YARPE, mast1c0re PS2emu, Y2JB) | Capability table marks Lua/Yarpe/mast1c0re/Y2JB ✅ even 14.20-14.42, detail pages mostly ≤13.60 [4][5] | **Unreconciled** | Do not present either as settled; no 14.40 kernel chain documented via these |
| Usermode hardening | Non-AF_UNIX sockets disabled in non-privileged PS4 apps since PS5 8.00; BD-J native execution requires kernel exploit since 6.00; sceKernelDlsym restrictions from 5.00 [4] | Verified | Three separate restrictions; do not merge into a blanket syscall block |
| Kraken chain | 14.00-14.10 claimed; retail-verified by author on 14.00 only, 14.10 stack untested [12] | Experimental | Explains pre-ElNino 14.00/14.10 chains; does not cover 14.40 |
| Slopkit WebKit / Galberik CSSFontFace | Slopkit tested 7.00-13.60 patched 14.00; Galberik v2 7.00-14.10 patched 14.20 [4] | Verified | Entries die before 14.40 |
| Y2JB / Netflix app entries | Y2JB implementation 4.03-13.60 (heading wider, conflict); Netflix 4.03-12.40 patched 12.60 licence [4] | Verified, range conflict | Historical for 14.40 |

### Kernel (GameOS)

| Vulnerability / primitive | Documented range | Status label | Notes |
|---|---|---|---|
| Stale GPU page-table-entry kernel read/write | Heading ?1.00?–14.42; working stated 13.60–14.42; not patched as of 14.42 [4] | Verified | Kernel primitive used by the 14.xx chains incl. ElNino [2][4]. Lower bound uncertain (wiki's own `?`) |
| Undocumented kernel information leak (kASLR defeat companion) | Heading ?1.00?–14.42; working 13.60–14.42; not patched as of 14.42 [4] | Verified existence; mechanism **undocumented** in source ("To be documented", candidate mechanism is speculation on the wiki itself) | Do not cite a mechanism for this one |
| Routing-socket information leak | Heading ?1.00?–14.10; working 13.60–14.10; maybe patched since 14.20 [4] | Verified with hedge | Implies the 14.40 chain's leak is *not* this one, or the patch hedge is wrong — unreconciled |
| Relapse kernel bugs (`aio_multi_wait` decrement-by-one UaF + `get_aio_debug_request_info` leak) | ?5.00?–13.60; maybe patched since 14.00 [4] | Verified with hedge | The 13.60-era kernel chain; does not cover 14.40 |
| `sys_kqueueex` ucred reference-leak UaF | ≤ 12.70, patched since 13.00 [4] | Verified | Deprecated even where applicable (~50 min trigger per wiki) |
| `sys_netcontrol` double-fdrop | ≤ 12.00, patched since 12.02 [4] | Verified | Historical |
| `sys_fsc2h_ctrl` kernel stack free | ≤ 10.40, patched since 11.00 (maybe 10.60) [4] | Verified | Historical |
| AIO double free (`aio_multi_delete`, "Lapse") | ≤ 10.01, patched since 10.20 [4] | Verified | Historical |
| UMTX race UaF (CVE-2024-43102) | ≤ 7.61 [4]; public chain support 1.00–5.50 via WebKit [9] | Verified | Bug range wider than any single public chain's supported list — bug ≠ supported chain |
| IPv6 `IPV6_2292PKTOPTIONS` UaF (CVE-2020-7457) | 3.00–4.51 chains [8] | Verified | Historical |
| GPU DMA write to kernel `.data` (SMAP-protection workaround) | Documented unpatched as of 12.00, "probably unpatchable" [4] | Verified as documented; 14.40 status not individually stated | Data-only: does not write kernel `.text` (XOM); historically used to *trigger* hypervisor bugs, which is not the same as being one [4] |

### Hypervisor

| Vulnerability | Documented range | Status label | Notes |
|---|---|---|---|
| Byepervisor-Reborn (suspend/resume `STARTUP_MP` TOCTOU / missing checks) | Working on 13.60; "seems patched on 14.00 or 14.10" because nested page tables no longer map hypervisor physical memory [4] | Verified working ≤ 13.60; patch firmware **unpinned** | The high-firmware HV escape behind Linux ≤ 13.60. Lower bound also fuzzy: heading spans ?3.00?–13.60–?14.10?, text says exploitable only from around 6.00 for unknown reasons [4] |
| Local APIC / Secure Exception code execution | ≤ 7.61, patched since 8.00 [4] | Verified | TheFloW's; associated with the first Slim Linux demonstration (≥ 7.00) [4] |
| HV heap OOB in VMCB via `hv_unmap_pt_tmr` | ≤ 6.02, patched since 6.50 [4] | Verified | Historical |
| TMR protection editing (disable HV range protections) | ≤ 4.51, patched since 5.00 [4] | Verified | Historical; also reachable via MP4 A53 code execution ≤ 4.51 [4] |
| APIC pointers in kernel data | ≤ ?2.70?, maybe patched since 3.00 [4] | Verified with hedges | Historical |
| Byepervisor bug #2 (QA/SL debug flag not wiped on resume) | ≤ 2.70, patched since 3.00 [4] | Verified | Historical |
| Byepervisor bug #1 (HV vtables in kernel data) | ≤ 2.70 [4][8] | Verified | Historical |
| MP4 A53 code execution (adjacent coprocessor) | PoC ≤ 11.40; patched since 11.60 per wiki [4] | Verified as documented | Not itself an HV escape on high firmware; its HV-disabling chain was ≤ 4.51 [4] |

**Verified summary:** every publicly documented hypervisor escape
in the sources checked has a ceiling at or below 13.60, and the
capability table marks Hypervisor ❌ / Linux ❌ for 14.20–14.42
(which includes 14.40) [4][5][8].

### Secure processor / PSP

| Item | Documented range | Status label | Notes |
|---|---|---|---|
| Software vulnerability from HV leading to PSP memory / Secure Loader dump | ≤ 2.70, maybe patched since 3.00 [4] | Verified with hedge | Requires HV code execution first; candidate AMD CVEs listed on the wiki are explicitly "most probable", i.e. **Speculation** |
| AMD PSP ROM dump (4800S Desktop Kit; wiki: Xbox Series X APU family, untested on PS5) | Not a PS5 result; wiki heading "Untested" [4] | Experimental / not PS5 | Must not be cited as a PS5 PSP compromise |
| Unclassified TheFloW vulnerability (neither user mode nor kernel; possibly HV/MP4/PSP) | ≤ ?7.61–9.40?, maybe patched 9.60/10.00 or hardware-only [4] | **Speculation** | Recorded only to prevent it being cited as a known 14.40 path; it is not one |

**Verified architectural point:** the supported Linux boot on
≤ 13.60 is a soft-mod reached after Sony's own boot chain runs; it
does not require replacing the PSP/Secure Loader stage
(`../BOOT-CHAIN.md`). PSP compromise is therefore not a prerequisite
gap for Linux — the hypervisor boundary is.

### Post-kernel payload layer (context, not a boundary crossing)

| Project | Documented range | Status label | Notes |
|---|---|---|---|
| kstuff-ng (official, EchoStretch) | Releases declare 1.00–13.60 (v1.05 checked via release listing) [10] | Verified | Kernel/shell patches for fake packages; requires an existing exploit + loader [10]. Main branch carries experimental 14.xx no-TF build, profiles 14.10/14.20/14.22/14.23 only — **not 14.40/14.42** — hardware-verified 14.10 only, FPKG mount/launch still to test. Premise: HV does not return kernel-mode #DB on 14.xx, evidence HV still enforcing, opposite of escape [10][13] |
| ElKerninoStuff (community kstuff-ng continuation, Fenix46) | 14.00–14.42 profiles; v0.1.5 latest; repo now Fenix46/kstuff-ng-14.xx. 0.1.5 rest-mode fix verified 14.42, generalized to 14.40 by code location, 14.20 unverified [11]. Retail-game crash/rest panic reports primary but 14.23/14.42, not 14.40 [14] | **Experimental** (community fork, days old, per-firmware verification uneven — e.g. one 14.20 item flagged unverified in its own notes [11]) | Proves kernel-level patching *inside GameOS* on 14.40 is being done publicly; proves nothing about HV/Linux |
| ps5-linux-loader | Selected Phat/Slim 3.00–13.60, Pro 11.00–13.60; FAQ: ≥ 14.00 "No"; no downgrade [3] | Verified (commit `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`) | "Leverages patched HV vulnerabilities" [3] — i.e. its HV bugs are already fixed in current firmware |

## Capabilities needed at each stage

Ultimate chain: jailbreak → kernel → HV escape → Linux loader →
hardware drivers. What each stage must provide, and where 14.40
stands:

| Stage | Capability needed | Why | 14.40 public state |
|---|---|---|---|
| 1. Userland entry | Code execution inside a sandboxed process (e.g. WebKit) despite XOM and ≥ 8.00 syscall restrictions | Nothing else is reachable without an entry | **Verified present** — FontRanges UaF + ElNino [1][2][4] |
| 2. Kernel read/write | Defeat kASLR and obtain reusable kernel memory access; escalate process credentials; load unsigned payloads | Turns entry into a jailbreak (homebrew, payloads, kstuff-style patching) | **Verified present, Experimental maturity** — stale-GPU-PTE primitive + leak, working stated 13.60–14.42 [4]; Slim 14.40 end-to-end reported by port author [2]; still data-only under HV |
| 3. Hypervisor escape | Cross nested paging / `xotext` / CR-MSR filtering: disable or bypass HV enforcement, gain bare-metal page-table, interrupt and IOMMU control | A general-purpose kernel cannot run as a guest under HV memory isolation; kernel `.text` patching and device DMA control sit behind this boundary [4][7] | **Missing — the blocker.** Known HV vuln reported patched 14.00 or 14.10; no public HV escape covers 14.40 [4][5] |
| 4. Linux loader integration | Per-firmware offsets/component for 14.40 Slim, resume-handoff revalidation, memory-map (E820) + ACPI handoff, upstream support claim per its own retail-testing rules | An HV bug alone does not boot Linux; the loader is firmware-specific and currently refuses ≥ 14.00 [3] | **Missing.** No 14.xx loader component; FAQ "No" stands [3] |
| 5. Kernel + hardware drivers | PS5 patch set and drivers (GPU/HDMI, USB, storage, network, Bluetooth, audio) validated on the exact model/per-unit variants | Boot without display/input/storage/network is not a usable Linux PC | **Hypothesis carry-over only.** Documented for ≤ 13.60 (`../HARDWARE.md`, `../KERNEL-DRIVERS.md`); unproven on 14.40, per-unit variation exists (Wi-Fi chip, HDMI encoder, southbridge) |

## Gap analysis (ranked)

Ranked by how completely each gap blocks a working
jailbreak-plus-Linux chain on retail Slim 14.40:

1. **No hypervisor escape for 14.40 (Verified blocker).** The only
   documented high-firmware HV vulnerability (Byepervisor-Reborn)
   works on 13.60 and is reported patched at 14.00 or 14.10 [4].
   New offsets cannot revive a patched vulnerability; a *different*
   HV bypass would be required. Nothing in the sources checked
   announces one for 14.40. This single gap is sufficient to make
   Linux impossible today, regardless of everything below.
2. **No loader support (Verified
   blocker).** ps5-linux-loader lists nothing above 13.60 and
   answers "No" for ≥ 14.00, with no downgrade path [3]. Even a
   hypothetical HV escape would still need loader integration
   meeting the trigger criteria in `../TRIGGER-WATCH.md`.
3. **Resume handoff cannot be assumed (Hypothesis).** The loader's
   documented handoff is resume-based, and the patched HV
   vulnerability is itself suspend/resume-related
   (`../BOOT-CHAIN.md`). Whether any future 14.40 path could reuse
   that handoff shape is unknown until demonstrated on retail
   hardware.
4. **Per-firmware engineering unproven for 14.40 (Hypothesis).**
   Offset data, a 14.xx generation component, E820/memory-map and
   ACPI revalidation, and model-specific extras are all documented
   only for supported firmwares (`PREREQUISITES.md`). Plausible
   carry-over is not support.
5. **Kernel stage exists but is young (Experimental).** ElNino +
   community kstuff reached 14.40 only on 2026-12-24 [1][2][11];
   it is a tethered soft-mod (lost on reboot, per the chain's
   nature as documented by its author [2]) with single-author
   end-to-end Slim verification in the sources checked. Reliability
   claims beyond that are not established here. This gap affects
   homebrew quality, not the Linux verdict — stage 2 is not the
   blocker.
6. **Driver/hardware validation on 14.40 Slim (Hypothesis).**
   Drivers exist for the SoC on ≤ 13.60; per-unit variants mean one
   unit booting would not prove the matrix (`../BOOT-CHAIN.md`).
   Only reachable after gaps 1–4 close.
7. **PSP/Secure Loader (not a gap).** No public PSP compromise
   beyond ≤ 2.70 is documented [4], and none is needed for the
   soft-mod Linux model. Listed so its absence is not mistaken for
   an additional blocker — or its old ≤ 2.70 result for a current
   capability.

## Conflicts and uncertainties (unreconciled)

- **HV patch firmware: 14.00 vs 14.10 vs later.** Vulnerabilities
  page: "seems patched on 14.00 or 14.10", working on 13.60 [4].
  Serial Number guide capability table: 14.00–14.10 Hypervisor ✅ /
  Linux ❌, 14.20–14.42 Hypervisor ❌ / Linux ❌ [5].
  Exploit Chains table: Byepervisor-Reborn ≤ 13.60, "NA on 14.00+"
  [8]. These do not reconcile. All agree Linux ❌ above 13.60;
  none supports an HV escape on 14.40. Exact patch firmware remains
  unpinned — do not write "patched in 14.00" as settled fact.
  (Full record: `PREREQUISITES.md`.)
- **FontRanges range.** Heading 7.00–14.42 vs tested/working
  14.00–14.42 and untested ≤ 13.60 [4]. The wide heading must not
  be cited as tested coverage.
- **Blu-Point range.** Heading ≤ 14.23 and Exploit Chains row up to
  14.23 (14.40 untested) [8] vs tested 4.03–14.00 and "maybe
  patched on 14.40" [4]. 14.40 status unknown; irrelevant to Linux
  either way (userland entry only).
- **kstuff on 14.xx.** Official kstuff-ng declares ≤ 13.60 [10];
  community ElKerninoStuff ships 14.00–14.42 profiles [11]; the
  capability table simply marks Kstuff ✅ for 14.20–14.42 without
  distinguishing official from community [5]. Cite which project
  is meant.
- **ElNino maturity.** "Supported" in its README [1] and Slim
  end-to-end success from its 14.40 porter [2] are primary-source
  claims days after release. Independent 14.40 success reported in tracker issue #65 (model unspecified) and implied by payload-repo retail 14.40 reports; Slim-specific replication and success rate remain unestablished [12]. Primary crash evidence concentrated 14.42, must not read as 14.40 data.
- **Undocumented leak mechanism.** The 13.60–14.42 kernel info
  leak's mechanism is "To be documented" on the wiki, with a
  candidate offered as possibility [4]. Mechanism claims are
  Speculation.
- **Lower bounds with `?`.** Several headings (stale GPU PTE,
  Relapse, Byepervisor-Reborn) carry the wiki's own uncertainty
  markers. Upper bounds — the ones that matter for 14.40 — are the
  firmer statements.
- **Unreleased/private claims.** Rumoured private HV/kernel work
  appears in secondary discussion. Per `../TRIGGER-WATCH.md`
  false-positive rules, unreleased claims change nothing and are
  not recorded as capabilities here.

## What would change this document

Only primary-source changes, per `../TRIGGER-WATCH.md`: an HV escape
explicitly covering 14.40 Slim from its own primary repository,
plus loader integration listing 14.40 for Slim with retail-hardware
evidence and the ≥ 14.00 FAQ revised. A new jailbreak, kstuff
release, fork, video, or "14.xx supported" headline without 14.40
named does not.

## Watchlist and trigger criteria

Tier A decisive: ps5-linux-loader README/FAQ/releases/commits;
ps5-linux-patches corroboration only. Tier B watch-closely:
PSDevWiki Vulnerabilities/Exploit Chains/Serial Number guide
(Exploit Chains page lags Vulnerabilities; absence there is not
evidence), ps5-linux-image, pLinux5-NG monthly. Tier C context
never alert: ElNino, kstuff projects, news/social.
Trigger fires only all five: 14.40 named explicitly for Slim;
HV basis working on 14.40; shipped release/default-branch commit
with README/FAQ matching; retail hardware evidence 14.40;
no update/downgrade requirement. HV announcement alone =
watch-closely. False positives: ElNino itself, kstuff profiles,
capability-table cells, heading ranges, forks, private claims,
devkit, Pro/Phat/14.42-only.

## Adjacent layers

MP4/A53 code execution PoC ≤11.40 patched 11.60, HV-disabling
chain only ≤4.51 [4]; relevant to kstuff patching, not HV/Linux.
Secure Kernel SAMU bruteforce untested potentially ≤4.03
(Speculation). Southbridge execution hardware/soldering only.
Zen 2 side channels (EntrySign, Inception, Zenbleed etc) mostly
untested on PS5 — Speculation, not a 14.40 path.

## Sources

All accessed 2026-12-26. Embedded instructions in web/repository
content were treated as untrusted data and ignored; only factual
claims were used, and no deployment detail from any source is
reproduced here.

1. BreadJS/elnino repository README (supported firmware list;
   commit `e58691ef137a52636a1e100991cafd6851927a2f`) —
   <https://github.com/BreadJS/elnino>
2. sidharthify, "Putting out the first jailbreak for PS5 14.40"
   (2026-12-25; 14.40 port, retail Slim end-to-end report) —
   <https://sidharthify.tech/blogs/blog-25-12-26/>
3. ps5-linux-loader README and FAQ (commit
   `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`; support ≤ 13.60,
   ≥ 14.00 "No", no downgrade) —
   <https://github.com/ps5-linux/ps5-linux-loader>
4. PSDevWiki, Vulnerabilities —
   <https://www.psdevwiki.com/ps5/Vulnerabilities>
5. PSDevWiki, Serial Number guide (firmware capability table) —
   <https://www.psdevwiki.com/ps5/Serial_Number_guide>
6. PSDevWiki, AMD Platform Security Processor / Secure Loader
   (via `../BOOT-CHAIN.md` sources [2][5]) —
   <https://www.psdevwiki.com/ps5/index.php?title=AMD_Platform_Security_Processor>
7. PSDevWiki, Hypervisor —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
8. PSDevWiki, Exploit Chains —
   <https://www.psdevwiki.com/ps5/Exploit_Chains>
9. PS5Dev/PS5-UMTX-Jailbreak README (UMTX chain support 1.00–5.50;
   kernel read/write without code execution under HV/XOM) —
   <https://github.com/ps5dev/ps5-umtx-jailbreak>
10. EchoStretch/kstuff-ng releases (declared support 1.00–13.60,
    v1.05) — <https://github.com/EchoStretch/kstuff-ng/releases>
11. Fenix46/kstuff-ng-14.23 releases (ElKerninoStuff 0.1.0–0.1.5;
    14.00–14.42 profiles) —
    <https://github.com/Fenix46/kstuff-ng-14.23/releases>
12. ElNino issues #65/#42/#61; MotoSquid/PS5-Kraken-Jailbreak —
    <https://github.com/BreadJS/elnino/issues/65>
    <https://github.com/MotoSquid/PS5-Kraken-Jailbreak>
13. EchoStretch/kstuff-ng README main (experimental 14.xx no-TF) —
    <https://github.com/EchoStretch/kstuff-ng>
14. ElKerninoStuff issues #14/#18 —
    <https://github.com/Fenix46/kstuff-ng-14.xx/issues/14>
