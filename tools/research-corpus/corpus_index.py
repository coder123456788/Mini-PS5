#!/usr/bin/env python3
"""Safe static indexer for public PS5 security-research documents.

Extracts *claims* (firmware mentions, capability keywords, URLs) from
local Markdown/text files supplied by the researcher. It never fetches
the network, never executes corpus content, and never upgrades a claim:
every extracted claim is labelled with the evidence tier the source
itself asserts (verified / experimental / theoretical / unknown) based
only on nearby wording, defaulting to ``unknown``.

Purpose: make the original-research corpus auditable — which source
claims what, for which firmware, with what confidence — so hypotheses
can be ranked without re-reading everything, and contradictions
(e.g. patch-boundary conflicts) surface mechanically.
"""
import argparse
import hashlib
import json
import re
import sys
from pathlib import Path

FW_RE = re.compile(r"\b(\d{1,2}\.\d{2})\b")
URL_RE = re.compile(r"https?://[^\s)>\]]+")
CAPABILITIES = {
    "hypervisor_escape": r"hypervisor escape|hv escape|bye?pervisor",
    "kernel_rw": r"kernel (data )?(r/w|read/write)",
    "kernel_text": r"kernel \.?text|xom",
    "payload_execution": r"payload|elfldr",
    "linux_boot": r"linux (boot|loader)",
    "nested_paging": r"nested paging|npt|slat",
    "iommu": r"iommu",
    "psp": r"\bpsp\b|secure processor",
}
TIER_WORDS = [
    ("verified", r"\bverified\b|\bdemonstrated\b|\breproduced\b"),
    ("experimental", r"\bexperimental\b|\bearly\b|\bcrash"),
    ("theoretical", r"\btheoretical\b|\bhypothesis\b|\bspeculat"),
    ("patched", r"\bpatched\b|\bfixed in\b"),
    ("unsupported", r"\bunsupported\b|\bnot supported\b"),
]


def tier_for(line: str) -> str:
    low = line.lower()
    for tier, pat in TIER_WORDS:
        if re.search(pat, low):
            return tier
    return "unknown"


def index_text(name: str, text: str) -> dict:
    claims = []
    for lineno, line in enumerate(text.splitlines(), 1):
        fws = sorted(set(FW_RE.findall(line)))
        caps = [c for c, pat in CAPABILITIES.items()
                if re.search(pat, line, re.I)]
        if caps:
            claims.append({
                "file": name, "line": lineno,
                "firmwares": fws, "capabilities": caps,
                "tier": tier_for(line),
                "mentions_14_40": "14.40" in fws,
                "text": line.strip()[:240],
            })
    return {
        "file": name,
        "sha256": hashlib.sha256(text.encode()).hexdigest(),
        "urls": sorted(set(URL_RE.findall(text))),
        "claims": claims,
    }


def index_paths(paths):
    docs = []
    for p in paths:
        p = Path(p)
        files = sorted(p.rglob("*.md")) if p.is_dir() else [p]
        for f in files:
            docs.append(index_text(str(f), f.read_text(errors="replace")))
    claims = [c for d in docs for c in d["claims"]]
    return {
        "documents": len(docs),
        "claims": len(claims),
        "claims_14_40": sum(c["mentions_14_40"] for c in claims),
        "by_tier": {t: sum(c["tier"] == t for c in claims)
                    for t, _ in TIER_WORDS + [("unknown", "")]},
        "by_capability": {c: sum(c in cl["capabilities"] for cl in claims)
                          for c in CAPABILITIES},
        "docs": docs,
    }


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--summary", action="store_true",
                    help="omit per-document detail")
    args = ap.parse_args(argv)
    result = index_paths(args.paths)
    if args.summary:
        result = {k: v for k, v in result.items() if k != "docs"}
    json.dump(result, sys.stdout, indent=2)
    print()
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
