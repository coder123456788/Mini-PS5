# Gap 1 — HV build provenance, PS5 Slim 14.40

Date 2026-12-26, head ff77251. Public/offline only. Kernel identity is
not HV identity; nearby firmware is not 14.40 HV identity.

## Provenance table

| Source | Identifier | Applies to | Confidence |
|---|---|---|---|
| MewX firmware list (community checksums of official PUPs) | System software `26.08-14.40.00.05-00.00.00.0.1`, build date 2026_1125, update PUP sha256 `f37bc3d0…b18e2`, recovery `f712bfa7…d189` | Whole 14.40 update package only; no component breakdown | High package identity; **zero** HV identity |
| ElNino porter report (Slim 14.40 end-to-end) | Firmware label 14.40, kernel data R/W + payload behaviour | Guest kernel behaviour on Slim 14.40 | High behaviour; no HV build named |
| Fenix46 kstuff-ng-14.23 tree `a71eb42` | `offsets/14_40.h` profile, layout assumed from 14.23 | Kernel offsets, profile-assumed | Medium kernel; nothing about HV |
| ps5-payload-dev/sdk (Dec 2026 commits) | `__kernel_init` firmware table incl. 14.40 | Kernel identification for payloads | High kernel label; not HV |
| PSDevWiki Hypervisor page | In-kernel HV <=2.70; separately loaded later; hypercalls 0xe–0x10 from 03.00.00.33 | Earlier generations, by firmware range | High for <=2.70/3.00 boundary; no build hash any generation |
| EchoStretch/Byepervisor | Completed FW list 1.00–2.70 | In-kernel HV generation | High that HV then lived in kernel binary |
| Sonic-Iso writeup; Fenix46 no-TF tree | Root-0 NPT unmapped 14.10; kernel #DB withheld 14.xx | HV behaviour change, 14.xx | Medium-high change happened; identity still unnamed |

No public source gives a 14.40 HV binary, hash, version string,
measurement, or build date. Every 14.40 identifier found names the
system-software package or the guest kernel, never the HV component.

## Strongest supported conclusion

14.40 runs *some* separately-loaded HV build (post-2.70 architecture)
that behaviourally enforces the kernel-data ceiling and differs from
<=13.60 (root-0 mapping gone by 14.10, #DB withheld 14.xx). Its exact
build identity and continuity with any earlier HV are undocumented.
Confidence: high identity is missing; high drift occurred; low on how
much <=2.70 design survives.

## Carry-forward rules

Legitimate: HV exists and enforces on 14.40 (behavioural); separate
component post-2.70; documented drift events at 3.00/8.00/14.10/14.xx.
Not legitimate: <=2.70 NPT/xotext/GMET/MSRPM specifics as 14.40 facts;
hypercall validation semantics; same HV build as 14.23 or 14.42;
kernel layout sharing implying HV sharing; PUP hash as HV measurement.

## Missing artifacts / uncertainty

HV binary/hash/version/measurement for any 14.xx; per-firmware HV
changelog; measured-on-14.40 boundary reports. Until one appears,
every 14.40 boundary claim stays behavioural or extrapolated, labelled
as such. This census is pass 1; per stopping criteria a second census
adding <5% new rows parks Gap 1 to watch-only.

## Next action

Add HV identity terms (version/measurement/hash disclosure) to the
existing disclosure watch triggers; no further census until a primary
source names a 14.xx HV build.

Sources: https://github.com/MewX/ps5-official-firmware-list ;
https://www.psdevwiki.com/ps5/index.php?title=Hypervisor ;
https://github.com/EchoStretch/Byepervisor ;
docs/ps5/ARCHITECTURE-GAPS-14.40.md and INTERCEPT-DELIVERY-14XX.md
in this repo.
