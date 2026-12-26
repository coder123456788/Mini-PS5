# PS5 14.40 Hypervisor Disclosure Watch

Implemented 2026-12-26, extending
[`tools/upstream-check/`](../../tools/upstream-check/README.md).
Target: PS5 Slim firmware **14.40**, preserved, never updated.
No speculative exploits are attempted on the console; this is a
read-only public-source watch.

## Sources (registry: `tools/upstream-check/hv_sources.json`)

Tier A, primary original researchers — only these can trigger:

- `ps5-linux/ps5-linux-loader` — Linux loader, firmware list/releases
- `PS5Dev/Byepervisor-Reborn` — original HV exploit implementation
- `BreadJS/elnino` — 14.40 kernel chain (not HV; support signal)
- `Gl0ttis/ps5-blu-point` — network RCE; 14.40 explicitly unknown
- `EchoStretch/kstuff-ng` — secondary fw-support signal, not a
  vulnerability disclosure
- `Fenix46/kstuff-ng-14.23` — 14.xx continuation, explicit 14.40
  kernel profile; HV identity/behaviour signal (kernel offsets
  alone are not HV identity)

Tier B, compilation — corroboration only, never sole trigger:

- PSDevWiki `Vulnerabilities`, `Exploit_Chains`, `Hypervisor`
  (fetch may be bot-blocked; failure is a warning, not fatal)
- `MewX/ps5-official-firmware-list` — package identity/checksums
  only; classified so package records never count as HV identity

Each registry entry records URL, tier, role and confidence.

## Classification (explicit 14.40 check)

Every new release/commit/wiki change is classified:

- **Trigger (exit 2), vulnerability:** hypervisor
  vulnerability/escape/PoC text AND explicit or range-including
  14.40 coverage, non-negated, from a tier-A source.
- **Trigger (exit 2), identity/provenance:** HV-bound build
  identifier, image/version metadata, separately-loaded component
  provenance, firmware-to-HV mapping, official HV-change
  disclosure, or reproducible 14.40 HV identification — tier-A
  AND **exact explicit 14.40** only. Nearby firmware (e.g. 14.42),
  ranges and `14.xx` wildcards are watch, never exact evidence.
  Package/PUP identifiers and kernel build identifiers/offsets
  never count as HV identity; identity stated unknown/undocumented
  is watch. Results carry `category`, `identity_verdict` and
  `identity_applicability` (`exact-14.40`/`nearby`/`range`/
  `wildcard`/`negated`/`absent`).
  Action for either trigger: fresh investigation only. Not proof,
  not readiness, no console action.
- **Watch (exit 3):** HV-relevant or 14.40-relevant but ambiguous
  — `14.xx` wildcard, nearby-firmware identity, tier-B only,
  patched/negated wording, FPKG/kstuff progress, 14.40 support
  change with no HV claim.
- **Ignore (exit 0):** everything else, and anything already in
  `hv_state.json` known/acknowledged fingerprints (dedupe).

Items carry source, disclosure date, link and confidence.
The research baseline (`baseline.json`, privilege matrix) is never
modified by the watch; only a manually verified investigation
following a trigger may update it.

## Usage

```sh
python3 tools/upstream-check/hv_watch.py            # live
python3 tools/upstream-check/hv_watch.py --json
python3 tools/upstream-check/upstream_check.py --hv # both watches
python3 tools/upstream-check/hv_watch.py --record   # after review,
                                                    # suppress re-alerts
python3 -m unittest discover -s tools/upstream-check/tests -v
```

Weekly cron, silent unless trigger, as in the upstream-check README.

## Live seed run, 2026-12-26

54 items across 5 tier-A repos; PSDevWiki fetches bot-blocked
(warning). Result: **watch only, no trigger** — ElNino 14.40
firmware-table commits (no HV claim) and kstuff-ng 14.xx build
commits (wildcard). All 54 fingerprints recorded in
`hv_state.json` after review; immediate re-run: exit 0,
54 duplicates suppressed, "no new HV disclosure affecting 14.40".
Baseline unchanged.

## Tests

Historical fixtures (Byepervisor-Reborn <=13.60, ElNino 14.40
no-HV, kstuff-ng 14.xx, loader FAQ "No") must never trigger.
Identity false-positive fixtures cover the MewX 14.40 package
record (negated), ElNino/Fenix46 kernel identifiers (identity
`none`), PSDevWiki <=2.70 generations, 14.xx behaviour drift and
a 14.42-only HV identity record (`nearby`) — none triggers.
Synthetic identity fixtures trigger only on exact-14.40 tier-A
build/mapping disclosures; tier-B, wildcard, range and
package/kernel-only records stay watch.
Synthetic fixtures cover tier-A explicit-14.40 HV PoC (trigger),
range including 14.40 (trigger), tier-B-only claim (watch),
patched/negated (no trigger), wildcard (watch), acknowledged
dedupe, `--record` second-run silence, and CLI exit codes.
