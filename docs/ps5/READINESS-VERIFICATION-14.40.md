# Mini-PS5 readiness verification — Slim 14.40 (2026-12-27)

Baseline `8bf953e`. Offline static audit only: pinned source trees and
recorded build outputs inspected; nothing deployed, executed on a
console, or modified on retail hardware. No deployment instructions.

## Verdict

**NO-GO for a defensible exact-chain 14.40 compatibility claim today.**
The interfaces line up statically, but the exact selected kstuff build
has no retail 14.40 test evidence, and no link is independently
console-verified by this project. GO only for continued offline work.

Single most important blocker: **Fenix46 `a71eb42` (v0.1.5) has no
documented retail 14.40 test** — v0.1.3 porter evidence does not
transfer, and its 14.40 A53 layout is assumed from 14.23 placement
with live re-verification at install time (its own README).

## Interface audit (static)

- ElNino `e58691e` ships `elfldr.elf` + `payloads/pldmgr_v0.6.6.elf`,
  both ELF64 little-endian x86-64 ET_DYN, PT_LOAD/DYNAMIC, no INTERP
  (readelf). Hashes `64f883bd…bea5` / `a8034055…39f` re-verified.
- elfldr `569a642`: sanity check requires ELF magic + phdr bounds;
  loader accepts ET_DYN (relocated) and ET_EXEC, applies
  R_X86_64_RELATIVE relocations, PT_LOAD segments, per-segment
  protections; supplies payload args (getpid, rwpipe, rwpair,
  kpipe_addr, kernel data base, payloadout). Socket server receives
  raw ELF bytes.
- Payload Manager `f4f014e`: identifies payloads by `.elf`/`.bin`
  extension (slot.c), ELF magic check for self-update/repository
  paths; launches by streaming file bytes to elfldr on loopback
  port 9021 (`ELFLDR_PORT`, ps5_launcher.c) with connect-retry.
  It does not parse kstuff internals, verify its hash, or check
  firmware compatibility — identification is filename/extension only.
- kstuff `a71eb42`: ELF64 x86-64 ET_DYN output `kstuff.elf`
  (2,031,528 B, sha256 `801743c4…4738`, double-build identical);
  requires existing exploit + loader supplying SDK payload args and
  kernel R/W (its README); `payload_get_args()` consumes rwpair/
  kpipe — matches elfldr's arg layout. Contains 14.40 offsets
  (`offsets/14_40.h`, case 0x1440), ShellCore 14_40 patches, FPKG
  profile 0x14400000 retail. No version handshake with Payload
  Manager; any `.elf` named appropriately is launchable, compatible
  or not.
- Mismatches/gaps: no component verifies the next component's
  identity/hash/firmware fit at load time; elfldr sanity check does
  not validate e_machine/e_type beyond loader branch; pldmgr
  transfer success means bytes sent, not payload success.

## Firmware evidence

- ElNino `e58691e`: README claims 14.40 supported, 14.40/14.42
  support credited to a contributor; project record: porter-tested
  end-to-end retail Slim 14.40 (external report). Exact SKU unknown,
  success rate unknown, no independent reproduction by Mini-PS5.
  Direct evidence in-tree is a support claim, not test logs.
- Fenix46 `a71eb42`: README hardware-verified claims are retail
  14.23 (primary) and 14.10 (no-TF); 14.40 listed as supported A53
  profile using 14.23 handler/dispatch placement, live re-verified
  at install. No retail 14.40 test documented at HEAD. v0.1.3
  porter-tested 14.40 externally; not transferable to v0.1.5.
- elfldr/pldmgr pins: provenance builds same size/layout as shipped
  binaries, not bit-identical (manifest). Shipped pldmgr title
  confirms `f4f014e`.

## Chain classification

| Link | Source | Build | Interface | External console | Independent console | Unknown |
|---|---|---|---|---|---|---|
| ElNino e58691e entry | verified | n/a (JS) | elfldr.elf shipped | porter Slim 14.40 reported | no | SKU, success rate |
| elfldr 569a642 | verified | built, hash differs from shipped | ET_DYN, args layout | via ElNino chain reported | no | shipped patch exactness |
| Payload Manager f4f014e | verified | built, title confirms pin | ext+magic, port 9021 stream | via ElNino chain reported | no | — |
| kstuff a71eb42 | verified | double-build identical hash | args match, 14.40 profile present | v0.1.3 only, not HEAD | no | HEAD retail 14.40 |
| HV access | — | — | — | none | no | missing entirely |
| Linux boot | loader ≤13.60 | — | — | none on 14.40 | no | blocked |

## Shortest path to defensible verdict

1. Obtain/document a primary retail Slim 14.40 test report for exact
   Fenix46 `a71eb42` hash `801743c4…4738` (external, with SKU,
   firmware build, success/failure logs) — or explicitly accept
   v0.1.3 pin instead and re-pin manifest to it.
2. Record ElNino porter evidence with SKU/success-rate, or downgrade
   claim to author-claimed.
3. Only then, explicit owner decision on any retail session; none
   authorised here.

## Linux objective stages

Slim 14.40 → jailbreak (external porter-reported, not independently
verified) → hypervisor access (**missing, no public 14.40 escape**)
→ Linux boot (**blocked**, loader ≤13.60). Parked avenues unchanged.
