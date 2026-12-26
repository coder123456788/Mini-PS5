# Research corpus indexer

Safe static analysis over local public-research documents. No network,
no execution of corpus content, no claim upgrading (unknown stays
unknown).

```sh
python3 tools/research-corpus/corpus_index.py --summary docs/ps5
python3 -m unittest discover -s tools/research-corpus/tests
```

Output: per-document SHA-256, URLs, and claims (firmwares,
capabilities, evidence tier from source wording, 14.40 flag).

## Claim audit

`audit_claims.py` flags candidate contradictions and unsupported
firmware-compatibility assertions in indexer output (negated
"verified", mixed-tier lines, polarity conflicts for the same
capability+firmware, range widening, stale self-counts, conflicting
E-tier definitions, confidence with no citation). Findings are
candidates for human review, never verdicts; see
`docs/ps5/RESEARCH-QUALITY-AUDIT.md`.

```sh
python3 tools/research-corpus/audit_claims.py --summary docs/ps5
python3 tools/research-corpus/audit_claims.py docs/ps5   # full findings
```
