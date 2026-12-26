# Patch-Boundary Timeline — 14.00 / 14.10 / 14.20

Checked 2026-12-26 against primary sources (ps5-linux-loader,
PSDevWiki, Sonic-Iso/soniciso1 writeup, PS5Dev Byepervisor-Reborn),
with secondary reporting used only where a primary post is no longer
retrievable, and labelled as such. Research/documentation only.
**No vulnerability is claimed here for 14.40, or for any firmware:**
this document reconciles *patch* claims about the last known
hypervisor bug class (the S3-resume `startup_mp` / Byepervisor-Reborn
class) and separates them from neighbouring kernel, WebKit, BD-JB
and A53/FPKG patches. Firmware 14.40 preserved, never updated.

## Verdict in one paragraph

The three numbers answer three different questions, which is why
they conflict when read as one claim. **14.00** is the last firmware
where the bug mechanism is reported present *in principle* (never
publicly demonstrated there). **14.10** is the first firmware with
the named fix: root-0 nested page tables no longer map hypervisor
physical memory. **14.20** is where separate layers were patched
(A53/FPKG method, a BD-JB entry, kernel/WebKit bugs) and where
community capability tables flip "Hypervisor" to ❌ — it is not
evidence the `startup_mp` fix landed in 14.20. The loader's
"≥14.00: No" is a *support* boundary, not a patch date. Confidence:
medium-high on the 14.10 fix (see §4 for why not high), high that
the class is closed by 14.20 at the latest and unavailable on
14.40. Sources: [Byepervisor-Reborn][byepervisor],
[Sonic-Iso writeup][sonic], [PSDevWiki Vulnerabilities][vulns],
[ps5-linux-loader][loader].

## 1. Timeline

Firmware release dates are as reported in secondary coverage;
Sony's public notes do not name the security fixes, so no date
below is a Sony-confirmed patch date for any specific bug
([ONE Jailbreak, 2026-10-06][onej-1410];
[ONE Jailbreak, 2026-10-21][onej-1420]).

| Date (2026) | Event | What it actually establishes | Source |
|---|---|---|---|
| before 2026-09-09 | Bug independently found by TheFloW, Jordy (reported to Sony HackerOne ~2026-09-09) and soniciso1 | Discovery/reporting predates 14.00; bounty process explains later patch timing, proves no patch firmware by itself | [PSDevWiki Vulnerabilities][vulns] |
| 2026-09-16 | Firmware 14.00 released; Relapse kernel bug patched in 14.00 | Kernel layer closed at 14.00. Says nothing about the HV mechanism | [ONE Jailbreak][onej-1410] (secondary) |
| 2026-10-01 | Firmware 14.10 released (security/stability notes) | Candidate fix firmware; Sony notes name no bug | [ONE Jailbreak][onej-1410] (secondary) |
| 2026-10-02 | Jordy posts HV bug "not patched in 14.10" | A claim later corrected; do not cite as current | [ONE Jailbreak][onej-1410] (secondary) |
| 2026-10-05 | Sonic-Iso posts correction: exploit no longer works on 14.10 because root-0 NPT no longer maps HV physical memory | The only *named-mechanism* fix claim, pinned to 14.10. Primary post no longer retrievable (account deleted); known via secondary reporting | [ONE Jailbreak][onej-1410] (secondary reporting of primary post) |
| 2026-10-12 | Sonic-Iso publishes S3-resume writeup; Byepervisor-Reborn repo created (2026-10-12) | Mechanism documented; writeup itself scopes hardware proof/static analysis to ≤13.60 and states preconditions (prior kernel compromise). It does **not**, in the fetched text, state a 14.10 patch | [Sonic-Iso writeup][sonic]; [Byepervisor-Reborn][byepervisor] |
| 2026-10-12 | Byepervisor-Reborn README: "6.xx–13.60", fully supported 13.60/13.20, 13.00 untested; "could work on 14.00 as well" with modifications not provided, no public 14.00 kernel exploit at that time | In-principle presence on 14.00 as an implementer claim; explicitly **not** provided/demonstrated there | [Byepervisor-Reborn][byepervisor] |
| 2026-10-14 | Jordy HackerOne bounty paid (per PSDevWiki) | Disclosure-economics date only; not a patch firmware | [PSDevWiki Vulnerabilities][vulns] |
| 2026-10-21 | Firmware 14.20 released; A53/FPKG method reported patched (verified by Arc Sama/drakmor per secondary), BD-JB bug patched, other kernel/WebKit fixes | Separate-layer patches. No primary source ties 14.20 to the root-0 NPT fix | [ONE Jailbreak][onej-1420] (secondary); [PSDevWiki Vulnerabilities][vulns] for WebKit 7.00–14.10 patched since 14.20 |
| checked 2026-12-26 | ps5-linux-loader: selected firmwares 3.00–13.60 (Phat/Slim), FAQ "Will higher >=14.00 firmwares be supported? No."; "leverages patched HV vulnerabilities" (plural) | Support/policy boundary and a statement its HV bugs are patched in current firmware. Does not date any single fix to 14.00 | [ps5-linux-loader][loader] |
| checked 2026-12-26 | PSDevWiki, three pages disagree (see §3) | Compilation-tier evidence; internal inconsistency is itself a finding | [Vulnerabilities][vulns]; [Exploit Chains][chains]; [Serial Number guide][serial] |

## 2. Conclusions, each with its source

1. **Last demonstrated firmware is 13.60** (13.20 also fully
   supported; 13.00 untested). Nothing audited demonstrates the
   class on 14.00 or above. [Byepervisor-Reborn][byepervisor]
2. **14.00 = present-in-principle, unimplemented.** The implementers
   say it "could work on 14.00 as well" with modifications not
   provided. That is a presence claim about the mechanism, not a
   demonstration, and this document makes no stronger claim.
   [Byepervisor-Reborn][byepervisor]
3. **14.10 = first firmware with the named fix.** Root-0 NPT no
   longer mapping HV physical memory is a specific, falsifiable
   mechanism change attributed to Sonic-Iso's 2026-10-05 correction
   of the 2026-10-02 "not patched" claim. No audited source names a
   competing mechanism change in 14.00 or 14.20 for this bug.
   [ONE Jailbreak reporting the post][onej-1410];
   mechanism background in [Sonic-Iso writeup][sonic].
4. **14.20 patched other layers, not (on audited evidence) this
   one.** A53/FPKG, BD-JB and WebKit/kernel items have their own
   14.20 patch claims; folding them into "HV patched in 14.2X"
   conflates layers. [ONE Jailbreak][onej-1420] (secondary);
   [PSDevWiki Vulnerabilities][vulns].
5. **Loader support ends at 13.60; ≥14.00 will not be supported.**
   This is consistent with every patch-date version above and
   discriminates between none of them. [ps5-linux-loader][loader]
6. **14.40 is beyond every version of the boundary.** Under the
   earliest (14.00), middle (14.10) or latest (14.20) reading, the
   class is closed before 14.40, and no audited primary source
   claims otherwise. [loader][loader]; [vulns][vulns];
   [serial][serial] (14.20–14.42 Hypervisor ❌ / Linux ❌).

## 3. Conflicts

### Resolved (as far as audited sources allow)

- **"Patched in 14.00" (loader FAQ / Exploit Chains "NA on
  14.00+") vs "could work on 14.00" (Byepervisor-Reborn).**
  Different predicates: availability/support vs mechanism
  presence. "NA" and "No" describe what is provided/supported;
  neither asserts the NPT change landed in 14.00.
  [loader][loader]; [chains][chains]; [byepervisor][byepervisor].
- **"HV patched in 14.20/14.2X" vs the 14.10 named fix.** The
  14.20 claims trace to A53/FPKG and entry/kernel patches plus
  capability-table flips, not to a root-0 NPT change. Resolved as
  layer conflation, subject to the unresolved items below.
  [onej-1420][onej-1420]; [serial][serial].
- **Jordy 2026-10-02 "not patched in 14.10" vs Sonic-Iso
  2026-10-05 correction.** Later, mechanism-specific correction
  supersedes the one-line claim. [onej-1410][onej-1410]
  (secondary).
- **Bounty timing vs patch timing.** Report ~2026-09-09 and
  payment 2026-10-14 bracket the 14.10 release but prove neither
  14.10 nor 14.20 as the fix firmware. [vulns][vulns].

### Unresolved

- **PSDevWiki internal inconsistency.** Vulnerabilities hedges
  "seems patched on 14.00 or 14.10, because Nested Page Tables no
  longer map the Hypervisor's own physical memory" (heading range
  ends "?14.10?"); Exploit Chains says "NA on 14.00+"; the Serial
  Number guide marks Hypervisor ✅ for 14.00–14.10 and ❌ for
  14.20–14.42. The ✅ for 14.10 directly contradicts conclusion 3
  and is unexplained (stale table, grouped range, or a
  private/unreleased claim are all possible; no source
  distinguishes them). Weighted below the named-mechanism claim,
  not dismissed. [vulns][vulns]; [chains][chains];
  [serial][serial].
- **Primary Sonic-Iso patch post not retrievable.** The writeup
  fetched 2026-12-26 documents the mechanism and ≤13.60 scope but
  does not state the 14.10 patch; that attribution rests on
  secondary reporting of his deleted-account posts. This caps
  confidence at medium-high. [sonic][sonic];
  [onej-1410][onej-1410].
- **Whether 14.00 received a partial mitigation** short of the
  NPT change, and the exact diff (PSDevWiki speculates SLAT
  relation), is undocumented in audited sources. [vulns][vulns].
- **No Sony advisory** names this bug or its fix firmware; Sony
  notes for 14.10/14.20 are generic. [onej-1410][onej-1410];
  [onej-1420][onej-1420] (secondary).
- **Whether the mechanism was ever exercised on 14.00** by anyone
  privately is unknowable from public sources and is not claimed
  either way here. [byepervisor][byepervisor].

## 4. Confidence

| Claim | Confidence | Basis |
|---|---|---|
| Demonstrated/supported ceiling 13.60 | High | Implementer README + loader table agree [byepervisor][byepervisor]; [loader][loader] |
| Mechanism present in principle on 14.00 | Medium | Single implementer claim, explicitly unprovided/undemonstrated [byepervisor][byepervisor] |
| Named root-0 NPT fix first in 14.10 | Medium-high | Specific mechanism + correction sequence, but primary post unavailable and PSDevWiki hedges/contradicts [onej-1410][onej-1410]; [vulns][vulns]; [serial][serial] |
| 14.20 as the `startup_mp` fix firmware | Low | 14.20 evidence is other layers; no named NPT claim [onej-1420][onej-1420] |
| Class closed by 14.20 at latest; unavailable on 14.40 | High | All readings converge; loader FAQ; serial table 14.20–14.42 ❌ [loader][loader]; [serial][serial] |
| Loader will not support ≥14.00 | High | Explicit FAQ [loader][loader] |

## 5. What would change this document

- A retrievable primary statement (Sonic-Iso, ChendoChap,
  TheFloW, Jordy, or Sony/HackerOne disclosure) naming the fix
  firmware and mechanism — would raise conclusion 3 to high or
  overturn it.
- PSDevWiki reconciling its three tables with a cited source for
  the 14.00–14.10 Hypervisor ✅.
- A binary-diff analysis of 14.00 vs 14.10 HV/NPT handling from a
  named researcher.
- None of these is required for the 14.40 verdict, which is
  unchanged under every reading above. Escalation criteria remain
  those in [`../TRIGGER-WATCH.md`](../TRIGGER-WATCH.md); this
  timeline is not a trigger.

## Sources (accessed 2026-12-26)

Primary:

- ps5-linux-loader — <https://github.com/ps5-linux/ps5-linux-loader>
  (commit `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3` when fetched)
- PS5Dev/Byepervisor-Reborn —
  <https://github.com/PS5Dev/Byepervisor-Reborn>
  (commit `ea04f7132b837087f552c57261cb800481a3a910` when fetched;
  repo created 2026-10-12)
- soniciso1 S3-resume writeup —
  <https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md>

Compilation (PSDevWiki; corroboration, never sole basis):

- Vulnerabilities —
  <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities&oldid=4917>
- Exploit Chains — <https://www.psdevwiki.com/ps5/Exploit_Chains>
- Serial Number guide —
  <https://www.psdevwiki.com/ps5/Serial_Number_guide>

Secondary (only for firmware dates and the unavailable Sonic-Iso
posts; labelled inline wherever used):

- ONE Jailbreak, 2026-10-06 —
  <https://onejailbreak.com/blog/ps5-14-00-jailbreak-unlikely-after-14-10-hypervisor-fix/>
- ONE Jailbreak, 2026-10-21 —
  <https://onejailbreak.com/blog/ps5-14-20-patches-recent-jailbreak-and-fpkg-bugs/>

[loader]: https://github.com/ps5-linux/ps5-linux-loader
[byepervisor]: https://github.com/PS5Dev/Byepervisor-Reborn
[sonic]: https://git.etawen.dev/soniciso1/ps5-hv-writeups/src/branch/main/s3-resume-startup_mp-ap-launch.md
[vulns]: https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities&oldid=4917
[chains]: https://www.psdevwiki.com/ps5/Exploit_Chains
[serial]: https://www.psdevwiki.com/ps5/Serial_Number_guide
[onej-1410]: https://onejailbreak.com/blog/ps5-14-00-jailbreak-unlikely-after-14-10-hypervisor-fix/
[onej-1420]: https://onejailbreak.com/blog/ps5-14-20-patches-recent-jailbreak-and-fpkg-bugs/
