#!/usr/bin/env python3
"""Audit indexer claims for contradictions and unsupported compatibility.

Static, offline, read-only. This does not decide truth: every finding is
a *candidate* for human review, with file/line so the reviewer can read
the surrounding context. It exists because corpus_index.py is a line
extractor with known blindnesses (negation, line wrapping, mixed-tier
lines, heading/requirement lines counted as claims); this tool flags
exactly those shapes plus firmware-compatibility assertions whose own
line carries no test evidence.

Finding kinds:
  negated_verified      tier=verified but the line negates the capability
                        ("no publicly verified hypervisor escape ...")
  verified_with_hedge   tier=verified alongside seems/maybe/unknown/...
  mixed_tier_line       one line asserts two+ evidence tiers; the single
                        tier the indexer assigns is lossy
  polarity_conflict     same capability+firmware asserted positively in
                        one line and negatively in another (candidate
                        contradiction; context may reconcile it)
  unsupported_compat    firmware support/range/profile assertion with no
                        test wording on the line, or with hedge wording
                        (heading/untested/generalized/listing/claim)
  range_widening        14.xx / X-Y range / through / ceiling wording
                        around a capability (continuous-range reading
                        of what may be discrete tested points)
  heading_or_requirement claim line is a heading or a missing/required/
                        conditional statement, not an existence claim
  verified_no_firmware  tier=verified capability claim naming no firmware
  doc_without_sources   document contains claims but zero URLs
  stale_corpus_count    "N claims" style self-count disagreeing with the
                        indexer run over the same paths
  tier_definition_conflict  E3/E4 defined differently in different docs
  confidence_no_basis   numeric/worded confidence with no citation marker
  duplicate_claim       identical claim text in more than one place
"""
import argparse
import json
import re
import sys
from collections import Counter, defaultdict
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from corpus_index import CAPABILITIES, FW_RE, TIER_WORDS, index_paths  # noqa: E402

HEDGE_RE = re.compile(
    r"\b(seems|maybe|probably|possibly|unknown|unreconciled|approaching|"
    r"reportedly|untested|unverified|hypothes\w*|speculat\w*|inference|"
    r"generalized|heading|placeholder)\b", re.I)
NEGATION_RE = re.compile(
    r"\b(no|not|never|none|missing|blocker|false|absence|unsupported|"
    r"patched)\b|❌", re.I)
POSITIVE_RE = re.compile(
    r"\b(verified|demonstrated|reproduced|supported|working|present|"
    r"exists|provides?)\b|✅", re.I)
COMPAT_RE = re.compile(
    r"\b(supported|support|working|works|through|ceiling|profiles?|"
    r"listed|listing|claims?|compatible|compatibility)\b|✅", re.I)
TESTED_RE = re.compile(
    r"\b(tested|reproduced|demonstrated|verified|end-to-end|retail|"
    r"hardware-verified|porter)\b", re.I)
RANGE_RE = re.compile(
    r"\b\d{1,2}\.\d{2}\s*[–—-]\s*\d{1,2}\.\d{2}\b|\b14\.xx\b|"
    r"\bthrough\s+\d{1,2}\.\d{2}\b|\bceiling\b", re.I)
REQUIREMENT_RE = re.compile(
    r"\b(missing|blocker|requires?|needed|would|satisf\w+|trigger|"
    r"must|only if|hypothes\w*)\b", re.I)
CITATION_RE = re.compile(r"\[\d+\]|https?://")
CONFIDENCE_RE = re.compile(
    r"confidence[^.\n]{0,40}\b(high|medium|low|\d+\s*%)|~\d+\s*%\+?", re.I)
E_DEF_RE = re.compile(
    r"E3[^.\n]{0,60}?(independent replication|integrated release)", re.I)


def _finding(kind, claim, detail):
    return {"kind": kind, "file": claim["file"], "line": claim["line"],
            "capabilities": claim["capabilities"],
            "firmwares": claim["firmwares"], "tier": claim["tier"],
            "detail": detail, "text": claim["text"]}


def _raw_lines(paths):
    """Full (untruncated) lines keyed by (file, lineno)."""
    out = {}
    for p in paths:
        p = Path(p)
        files = sorted(p.rglob("*.md")) if p.is_dir() else [p]
        for f in files:
            for i, line in enumerate(
                    f.read_text(errors="replace").splitlines(), 1):
                out[(str(f), i)] = line.strip()
    return out


def audit_paths(paths):
    result = index_paths(paths)
    raw = _raw_lines(paths)
    findings = []
    claims = []
    for doc in result["docs"]:
        if doc["claims"] and not doc["urls"]:
            findings.append({
                "kind": "doc_without_sources", "file": doc["file"],
                "line": 0, "capabilities": [], "firmwares": [],
                "tier": "unknown",
                "detail": f"{len(doc['claims'])} claims, 0 URLs in document",
                "text": ""})
        claims.extend(doc["claims"])

    polarity = defaultdict(lambda: {"positive": [], "negative": []})
    seen_text = {}

    for claim in claims:
        line = raw.get((claim["file"], claim["line"]), claim["text"])
        low = line.lower()
        tiers_present = [t for t, pat in TIER_WORDS if re.search(pat, low)]

        negated = re.search(
            r"\b(no|not|never|none)\b[^.|]{0,40}"
            r"\b(verified|demonstrated|reproduced)\b|"
            r"\bverified\s+(blocker|absence|distinction)\b|"
            r"\b(missing|patched|false today)\b[^.|]{0,60}"
            r"\b(demonstrated|verified)\b", line, re.I)
        if claim["tier"] == "verified" and negated:
            findings.append(_finding(
                "negated_verified", claim,
                "verified wording in a negated/absence statement; "
                "indexer tier must not be read as capability present"))
        elif claim["tier"] == "verified" and HEDGE_RE.search(line):
            findings.append(_finding(
                "verified_with_hedge", claim,
                "verified wording alongside hedge wording on same line"))
        if len(tiers_present) > 1:
            findings.append(_finding(
                "mixed_tier_line", claim,
                f"line carries tiers {tiers_present}; indexer kept "
                f"only '{claim['tier']}'"))
        if line.startswith("#") or REQUIREMENT_RE.search(line):
            findings.append(_finding(
                "heading_or_requirement", claim,
                "heading/missing/conditional line counted as a claim"))
        if claim["tier"] == "verified" and not claim["firmwares"]:
            findings.append(_finding(
                "verified_no_firmware", claim,
                "verified capability claim naming no firmware"))
        if (claim["firmwares"] or RANGE_RE.search(line)) \
                and COMPAT_RE.search(line):
            if HEDGE_RE.search(line):
                findings.append(_finding(
                    "unsupported_compat", claim,
                    "compatibility assertion with hedge wording "
                    "(heading/untested/generalized/listing/unknown)"))
            elif not TESTED_RE.search(line) and not CITATION_RE.search(line):
                findings.append(_finding(
                    "unsupported_compat", claim,
                    "compatibility assertion with neither test wording "
                    "nor a citation marker on the line"))
        if RANGE_RE.search(line) and (claim["capabilities"]
                                      or COMPAT_RE.search(line)):
            findings.append(_finding(
                "range_widening", claim,
                "range/wildcard/ceiling wording; check discrete tested "
                "points are not being read as continuous coverage"))
        norm = re.sub(r"\W+", " ", low).strip()
        if norm in seen_text:
            findings.append(_finding(
                "duplicate_claim", claim,
                f"identical to {seen_text[norm]['file']}:"
                f"{seen_text[norm]['line']}"))
        else:
            seen_text[norm] = claim

        # Polarity: a negated line is negative even if it says
        # "verified"; a requirement line asserts nothing either way.
        if REQUIREMENT_RE.search(line) or line.startswith("#"):
            continue
        side = None
        if NEGATION_RE.search(line):
            side = "negative"
        elif POSITIVE_RE.search(line):
            side = "positive"
        if side:
            for cap in claim["capabilities"]:
                for fw in claim["firmwares"]:
                    polarity[(cap, fw)][side].append(claim)

    for (cap, fw), sides in sorted(polarity.items()):
        if sides["positive"] and sides["negative"]:
            pos, neg = sides["positive"][0], sides["negative"][0]
            findings.append({
                "kind": "polarity_conflict", "file": pos["file"],
                "line": pos["line"], "capabilities": [cap],
                "firmwares": [fw], "tier": pos["tier"],
                "detail": (f"{cap} on {fw}: positive at "
                           f"{pos['file']}:{pos['line']} vs negative at "
                           f"{neg['file']}:{neg['line']} "
                           f"({len(sides['positive'])} positive / "
                           f"{len(sides['negative'])} negative lines)"),
                "text": pos["text"]})

    # Lines the indexer never extracts (no capability keyword) can
    # still carry tier definitions and confidence claims; scan raw.
    raw_e_defs = defaultdict(list)
    for (file, lineno), line in sorted(raw.items()):
        m = E_DEF_RE.search(line)
        if m:
            raw_e_defs[m.group(1).lower()].append((file, lineno, line))
        if CONFIDENCE_RE.search(line) and not CITATION_RE.search(line):
            findings.append({
                "kind": "confidence_no_basis", "file": file,
                "line": lineno, "capabilities": [], "firmwares": [],
                "tier": "unknown",
                "detail": "confidence stated with no citation marker "
                          "on the line",
                "text": line[:240]})
        if re.match(r"^-?\s*https?://", line) and any(
                re.search(pat, line, re.I) for pat in CAPABILITIES.values()):
            findings.append({
                "kind": "source_list_claim", "file": file,
                "line": lineno, "capabilities": [], "firmwares": [],
                "tier": "unknown",
                "detail": "source-list URL line counted as a claim "
                          "(capability keyword inside the URL)",
                "text": line[:240]})
    if len(raw_e_defs) > 1:
        for variant, places in sorted(raw_e_defs.items()):
            for file, lineno, line in places:
                findings.append({
                    "kind": "tier_definition_conflict", "file": file,
                    "line": lineno, "capabilities": [], "firmwares": [],
                    "tier": "unknown",
                    "detail": (f"E3 defined as '{variant}' here; other "
                               f"documents define it differently: "
                               f"{sorted(raw_e_defs)}"),
                    "text": line[:240]})

    # Self-counts written in the corpus vs this indexer run.
    actual = {"claims": result["claims"],
              "mention_14_40": result["claims_14_40"],
              "tier_unknown": result["by_tier"]["unknown"]}
    count_patterns = [
        ("claims", re.compile(r"\b(\d+)\s+claims\b")),
        ("mention_14_40", re.compile(r"\b(\d+)\s+mention\s+14\.40\b")),
        ("tier_unknown", re.compile(r"\b(\d+)\s+tier-unknown\b")),
    ]
    for (file, lineno), line in sorted(raw.items()):
        for key, pat in count_patterns:
            m = pat.search(line)
            if m and int(m.group(1)) != actual[key]:
                findings.append({
                    "kind": "stale_corpus_count", "file": file,
                    "line": lineno, "capabilities": [], "firmwares": [],
                    "tier": "unknown",
                    "detail": (f"text says {m.group(1)} ({key}); indexer "
                               f"over these paths now returns "
                               f"{actual[key]}"),
                    "text": line[:240]})

    findings.sort(key=lambda f: (f["kind"], f["file"], f["line"]))
    return {
        "documents": result["documents"], "claims": result["claims"],
        "claims_14_40": result["claims_14_40"],
        "by_tier": result["by_tier"],
        "findings": len(findings),
        "by_kind": dict(sorted(Counter(
            f["kind"] for f in findings).items())),
        "finding_list": findings,
    }


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("paths", nargs="+")
    ap.add_argument("--summary", action="store_true",
                    help="omit the per-finding list")
    ap.add_argument("--strict", action="store_true",
                    help="exit 1 if any finding is reported")
    args = ap.parse_args(argv)
    result = audit_paths(args.paths)
    if args.summary:
        result = {k: v for k, v in result.items() if k != "finding_list"}
    json.dump(result, sys.stdout, indent=2)
    print()
    return 1 if (args.strict and result["findings"]) else 0


if __name__ == "__main__":
    raise SystemExit(main())
