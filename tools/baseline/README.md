# Baseline — PS5 Slim 14.40 privilege matrix

Machine-readable form of the privilege verdict in
[`docs/ps5/FEASIBILITY-14.40.md`](../../docs/ps5/FEASIBILITY-14.40.md)
and [`docs/ps5/ELNINO-DEEP-DIVE.md`](../../docs/ps5/ELNINO-DEEP-DIVE.md),
checked 2026-12-26. It records facts and evidence tiers only — no
exploit, deployment, or boot instructions.

[`privilege-matrix.json`](privilege-matrix.json) contains:

- `target`: PS5 Slim, firmware 14.40 (preserved, never updated).
- `linux_boot: false` and `hv_escape: false`, plus the
  `trigger_evidence` block from
  [`docs/TRIGGER-WATCH.md`](../../docs/TRIGGER-WATCH.md) (not fired).
- `capabilities`: each privilege with a status of `available`,
  `separate-experimental`, `not-claimed`, or `no`; an evidence tier
  (E0 claim/absence, E1 public code/listing, E2 developer end-to-end
  on exact firmware+model, E3 independent replication, E4 broad
  quantified reliability); and `source_refs` into `sources`.
  Kernel data R/W is recorded separately from kernel-text control
  and hypervisor access — they are not the same privilege.
- `combinations`: firmware/hardware/subject rows classified
  `reproduced` (exact firmware+model end-to-end evidence, >=E2) or
  `theoretical` (listing/claim/conflict only, at most E1). The
  reproduced Slim 14.40 entry is the external porter's retail-Slim
  run, not a test by this project. Supported <=13.60 Linux rows are
  contrast only: they are not evidence for 14.40, and downgrading
  is impossible.

## Validate

Python 3, standard library only, no network:

```sh
python3 tools/baseline/validate_baseline.py          # exit 0 = valid
python3 tools/baseline/validate_baseline.py --json   # machine-readable
```

The validator enforces, among other invariants: status/classification/
tier enums and tier-vs-claim consistency; every row citing existing
sources; the reproduced Slim 14.40 entry and required capability rows
being present; and — the point of the exercise — `linux_boot` /
`hv_escape` cannot become true (top level, capability row, or any
>=14.00 combination) without complete trigger evidence: all five
trigger criteria true with primary sources cited, scoped to Slim
14.40 only. A homebrew entry, payload loader, or kstuff/FPKG result
never satisfies that.

## Tests (offline)

```sh
python3 -m unittest discover -s tools/baseline/tests -v
```

Negative cases cover flipping linux/hv claims without (or with
incomplete) trigger evidence, widening a claim to another model,
unknown statuses, tier inflation, missing/dangling sources, and
losing the reproduced Slim 14.40 anchor entry. A fully-triggered
hypothetical baseline is also tested, so the validator is proven not
to be hardcoded to `false`.

Updating the baseline: change the JSON and its `checked` date
together, keep `source_refs` pointing at primary sources, and run the
validator plus tests before committing. A verdict change to
`linux_boot: true` additionally requires the trigger watch to have
fired in primary sources that day.

Boundary operations + minimum Linux capabilities are in the
matrix; render with `python3 tools/baseline/boundary_report.py`
(`--check` validates only).
