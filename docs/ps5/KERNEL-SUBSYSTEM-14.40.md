# Kernel subsystem track — 2026-12-26 (from 626b7d2)

Parked avenues not reopened: APIC/#SX, hypercall validation, root-0 resume,
DMA/PSP, TF/#DB.

## Inventory (14.xx evidence first)

| Surface | PS5 vs upstream FreeBSD | 14.xx evidence | Class |
|---|---|---|---|
| Sony AIO (syscalls ~662-670, group/request model) | Custom; no FreeBSD equivalent (upstream POSIX AIO is kaio) | Relapse aio_multi_wait UAF ≤13.60, maybe patched 14.00 (PSDevWiki Vulnerabilities, crawled 2026-12-26); P9-2 analysis on 14.22 decompile | Kernel-only |
| GPU stale-PTE / shared memory (ElNino kernel stage) | Sony gc/dmem, no upstream equivalent | Demonstrated Slim 14.40 kernel data R/W (sidharthify.tech 2026-12-25) | Kernel-only; DMA-adjacent, parked |
| umtx / kqueueex / routing socket | FreeBSD-derived, Sony-modified | Historical UAFs/leaks ≤12.70 / ≤13.60, patched or maybe-patched 14.00 | Kernel-only |
| Device NID ioctls (gc, dce, ajm, dmem, camera, usb, hid, bt...) | Sony NID-hash codes, not FreeBSD _IOC | 14.10 inventory: 34/76 nodes open, 13.60 NIDs dead on 14.10 (marwanmohamed.ca, audited 2026-10-21) | Kernel-only, no candidate |
| pmap / XOM granularity | Sony xotext bit 58 in NPT, HV-enforced | Userland XOM confirmed 14.00; kernel text XOM needs HV compromise (ps5dev.github.io/ps5-wiki/xom) | HV boundary itself, already mapped |
| dynlib / jitshm / security_flags | Sony SELF + auth attributes | ElNino 14.40 writes security_flags via GPU copy; payload exec only | Kernel-only |

## Strongest candidate investigated: AIO P9-2 (aio_submit_cmd error path)

Source: ZigZagBoi1/V14.00-v14.23-Research `POCs/08-aio-p9-2-submit-cmd-race.md`
(SHA 391518e), static analysis of decompiled 14.22 kernel, never run on console.
Claim: error-path teardown re-looks-up a published group ID without the NULL /
identity checks sibling `aio_multi_delete` applies. Authors' own downgrade:
conservative reading is same-object cleanup (dangling ID at worst); wrong-object
teardown needs ID-slot reuse across a 3-bit generation wrap; no corruption,
primitive, or hardware demonstration; most likely failure outcome is panic.
Reachability on 14.00 reported, not measured; nothing measured on 14.40
(kernel reported shared 14.23→14.40 by sidharthify, researcher claim).

Demonstrably different from upstream: entire Sony AIO syscall family and its
per-process ID-table/group lifetime model have no FreeBSD counterpart, so
upstream kaio review cannot confirm or reject P9-2.

Not eliminated before: previous tracks excluded kernel subsystems; AIO sibling
paths were not audited. But materiality fails: even if P9-2 were real, it is a
kernel-data primitive of the class ElNino already demonstrates on Slim 14.40.
It crosses no kernel→hypervisor boundary and changes nothing about Linux boot.

## Verdict

No credible new HV-relevant candidate in kernel subsystems on current public
evidence. P9-2 is the strongest 14.xx-evidenced lead and it is unverified,
self-downgraded, and kernel-only.

Confirm/reject evidence that would matter: primary 14.40-applicable disclosure
of a kernel subsystem flaw whose effect reaches HV-owned state (NPT, xotext,
IOMMU, CR/MSR) — not another kernel R/W.
Safe next experiment: none on console. Offline only: watch PSDevWiki
Vulnerabilities + AIO research repo for P9-2 hardware verdict or HV-relevant
disclosure.
Kill criterion: met for this track — strongest candidate is kernel-only and
unverified. Park; reopen only on primary HV-relevant evidence.
