#!/usr/bin/env python3
"""PS5 14.40 hypervisor disclosure watch.

Extends upstream_check.py (loader firmware-support list) with a
disclosure watch over the credible primary sources in
hv_sources.json: original researchers' repositories first, PSDevWiki
compilations as corroboration only.

For every new item (GitHub release/commit, wiki page change) it
classifies the text and checks explicitly whether firmware 14.40 is
affected:

  trigger  Either (a) HV vulnerability / escape / PoC text, or
           (b) HV identity/provenance evidence (build identifier,
           image/version metadata, separately-loaded component
           provenance, firmware-to-HV mapping, official HV-change
           disclosure, reproducible 14.40 HV identification), AND
           explicit, non-negated 14.40 coverage from a tier-A
           primary source. Identity triggers require exact 14.40:
           nearby firmware, ranges and 14.xx wildcards are watch
           only, and package/kernel identifiers never count as HV
           identity. Means: start a fresh investigation. Never
           means "proven", never a reason to update/touch the
           console, and never updates the research baseline by itself.
  watch    HV-relevant or 14.40-relevant, but ambiguous (14.xx
           wildcard, nearby-firmware identity, tier-B only,
           negated/patched wording, FPKG-only progress). Recorded,
           no investigation triggered.
  ignore   Everything else.

Dedupe: hv_state.json holds known/acknowledged item fingerprints.
An item already recorded never re-alerts. Baseline files
(baseline.json, tools/baseline/privilege-matrix.json) are never
modified by this tool; only a manually verified investigation may
update them.

Exit codes mirror upstream_check.py:
  0 no trigger/watch, 2 trigger, 3 watch, 1 error.

Python 3 standard library only. No exploit instructions, no
notifications, no personal data.
"""

import argparse
import hashlib
import json
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_SOURCES = HERE / "hv_sources.json"
DEFAULT_STATE = HERE / "hv_state.json"
USER_AGENT = "mini-ps5-hv-watch/1.0 (public disclosure watcher)"
TARGET_FW = "14.40"

HV_RE = re.compile(
    r"\b(hypervisor|hv)\b[^.\n]{0,60}\b(escape|bypass|exploit|vulnerab\w*|"
    r"compromis\w*|poc|proof.of.concept|dump|read/write|r/w)\b|"
    r"\b(escape|bypass|exploit|vulnerab\w*|compromis\w*)\b[^.\n]{0,60}"
    r"\b(hypervisor|hv)\b|"
    r"\b(byepervisor|vmcb|nested page table|npt|xom|xotext)\b",
    re.IGNORECASE)
FW_1440_RE = re.compile(r"\b14\.40\b")
FW_RANGE_1440_RE = re.compile(
    r"(?:<=?|up to|through|thru)\s*14\.(?:4[0-9]|[5-9][0-9])\b|"
    r"\b\d{1,2}\.\d{2}\s*[-–]\s*14\.(?:4[0-9]|[5-9][0-9])\b",
    re.IGNORECASE)
FW_WILDCARD_RE = re.compile(r"\b14\.(?:xx|x)\b", re.IGNORECASE)
FW_ANY_RE = re.compile(r"\b1[0-9]\.\d{2}\b")
NEGATION_RE = re.compile(
    r"\b(patched|not working|does not work|doesn't work|unsupported|"
    r"not supported|no longer|fixed in|not affected|not provided|"
    r"not applicable|inapplicable|no hypervisor|no hv|without hypervisor)\b", re.IGNORECASE)
SUPPORT_RE = re.compile(
    r"\b(support\w*|works on|tested on|firmware)\b", re.IGNORECASE)
# Identity evidence must bind an identity noun to the hypervisor
# itself. A package/PUP hash or a kernel build identifier elsewhere
# in the text therefore cannot match: the HV subject is required
# inside the same phrase.
_IDENTITY_NOUN = (
    r"(?:build\s+(?:id|identifier|hash|version|date|metadata)|"
    r"image\s+(?:hash|sha-?256|version|metadata|identifier)|"
    r"binary\s+(?:hash|sha-?256|version|identifier)|"
    r"version\s+(?:string|metadata|identifier)|"
    r"sha-?256|hash|measurement|provenance|identity|"
    r"component\s+(?:provenance|identity|version|hash))")
HV_IDENTITY_RE = re.compile(
    r"\b(?:hypervisor|hv)\b[^.\n]{0,50}?\b" + _IDENTITY_NOUN + r"\b|"
    r"\b" + _IDENTITY_NOUN + r"\b[^.\n]{0,50}?\b(?:hypervisor|hv)\b|"
    r"\bseparately[-\s]loaded\s+(?:hypervisor|hv)\b[^.\n]{0,60}?"
    r"\b(?:provenance|component|build|version|image|identified|"
    r"origin|source)\b|"
    r"\bfirmware[-\s]to[-\s](?:hypervisor|hv)\b[^.\n]{0,40}?"
    r"\b(?:mapping|build|version)\b|"
    r"\b(?:hypervisor|hv)\s+(?:build\s+)?mapping\b|"
    r"\b(?:official|technical)\s+disclosure\b[^.\n]{0,80}?"
    r"\b(?:hypervisor|hv)\b[^.\n]{0,60}?"
    r"\b(?:change\w*|build|version|firmware)\b|"
    r"\b(?:hypervisor|hv)\s+changes?\b[^.\n]{0,60}?"
    r"\b(?:firmware|generation\w*|between)\b|"
    r"\breproducib\w*\b[^.\n]{0,80}?\b(?:hypervisor|hv)\b"
    r"[^.\n]{0,60}?\b(?:identif\w*|implementation|build|version)\b|"
    r"\bidentif\w*\b[^.\n]{0,60}?\b(?:hypervisor|hv)\b"
    r"[^.\n]{0,40}?\b(?:implementation|build|version)\b",
    re.IGNORECASE)
IDENTITY_NEGATION_RE = re.compile(
    r"\b(unknown|undocumented|unidentified|unnamed|not\s+(?:identified|"
    r"documented|known|named|provided)|no\s+(?:public\s+)?"
    r"(?:hypervisor|hv)\s+(?:build|identity|version|hash)|"
    r"identity\s+(?:is\s+)?(?:unknown|missing|undocumented))\b",
    re.IGNORECASE)
# Package/kernel identity subjects: recorded as a reason, never as
# HV identity evidence.
NON_HV_IDENTITY_RE = re.compile(
    r"\b(?:system\s+software|update\s+package|package|pup|kernel)\b"
    r"[^.\n]{0,50}?\b(?:build|version|hash|sha-?256|identifier|"
    r"offsets?|profile)\b", re.IGNORECASE)
FW_NEARBY_RE = re.compile(r"\b14\.(?:0\d|1\d|2\d|3\d|4[1-9]|[5-9]\d)\b")


class WatchError(Exception):
    """Fetch or parse failure -> exit 1."""


def fingerprint(source_id, item_id, title):
    raw = "%s|%s|%s" % (source_id, item_id, title.strip().lower())
    return hashlib.sha256(raw.encode("utf-8")).hexdigest()[:16]


def fetch(url, timeout):
    request = urllib.request.Request(
        url, headers={"User-Agent": USER_AGENT,
                      "Accept": "application/vnd.github+json"})
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            charset = response.headers.get_content_charset() or "utf-8"
            return response.read().decode(charset, errors="replace")
    except (urllib.error.URLError, OSError, ValueError) as exc:
        raise WatchError("fetch failed for %s: %s" % (url, exc)) from exc


def classify_identity(text, tier):
    """Classify HV identity/provenance evidence in one text.

    Return (verdict, applicability, reasons):
      verdict       'trigger' | 'watch' | 'none'
      applicability 'exact-14.40' | 'nearby' | 'range' |
                    'wildcard' | 'negated' | 'absent'
    Trigger requires tier-A, exact explicit 14.40, HV-bound
    identity evidence, and no unknown/undocumented negation near
    that evidence. Nearby firmware is extrapolation, never exact.
    """
    matches = list(HV_IDENTITY_RE.finditer(text))
    if not matches:
        reasons = []
        if NON_HV_IDENTITY_RE.search(text):
            reasons.append("package/kernel identifier only: not HV "
                           "identity evidence")
        return "none", "absent", reasons
    reasons = ["HV identity/provenance evidence"]
    negated = any(
        IDENTITY_NEGATION_RE.search(
            text[max(0, m.start() - 80):m.end() + 80])
        for m in matches)
    if negated:
        return "watch", "negated", reasons + [
            "identity stated unknown/undocumented: no identification"]
    if FW_1440_RE.search(text):
        if tier.startswith("A"):
            return "trigger", "exact-14.40", reasons + [
                "exact 14.40, tier-A primary source: provenance "
                "investigation required"]
        return "watch", "exact-14.40", reasons + [
            "exact 14.40 but tier-B compilation only: corroborate "
            "in primary source"]
    if FW_RANGE_1440_RE.search(text):
        return "watch", "range", reasons + [
            "firmware range, no exact 14.40 identification"]
    if FW_WILDCARD_RE.search(text):
        return "watch", "wildcard", reasons + [
            "14.xx wildcard: 14.40 applicability ambiguous"]
    if FW_NEARBY_RE.search(text):
        return "watch", "nearby", reasons + [
            "nearby firmware only: extrapolation to 14.40 not "
            "established"]
    return "watch", "absent", reasons + [
        "no firmware applicability stated"]


def classify(text, tier):
    """Return (verdict, fw_1440, reasons) for one disclosure text.

    verdict: 'trigger' | 'watch' | 'ignore'
    fw_1440: 'explicit' | 'range' | 'wildcard' | 'negated' | 'absent'
    """
    reasons = []
    hv = bool(HV_RE.search(text))
    if hv:
        reasons.append("hypervisor-relevant text")
    explicit = bool(FW_1440_RE.search(text))
    in_range = bool(FW_RANGE_1440_RE.search(text))
    wildcard = bool(FW_WILDCARD_RE.search(text))
    negated = False
    # Negation counts only when it sits near an HV or 14.40 mention.
    for match in list(HV_RE.finditer(text)) + list(FW_1440_RE.finditer(text)):
        window = text[max(0, match.start() - 80):match.end() + 80]
        if NEGATION_RE.search(window):
            negated = True
            break
    if negated:
        fw = "negated"
        reasons.append("negated/patched wording near HV/14.40 mention")
    elif explicit:
        fw = "explicit"
        reasons.append("explicit 14.40 mention")
    elif in_range:
        fw = "range"
        reasons.append("firmware range includes 14.40")
    elif wildcard:
        fw = "wildcard"
        reasons.append("14.xx wildcard (ambiguous for 14.40)")
    else:
        fw = "absent"
    if hv and fw in ("explicit", "range"):
        if tier.startswith("A"):
            return "trigger", fw, reasons + [
                "tier-A primary source: fresh investigation required"]
        return "watch", fw, reasons + [
            "tier-B compilation only: corroborate in primary source"]
    identity_verdict, _applicability, identity_reasons = \
        classify_identity(text, tier)
    if identity_verdict == "trigger":
        return "trigger", fw, reasons + identity_reasons
    if identity_verdict == "watch":
        return "watch", fw, reasons + identity_reasons
    if identity_reasons:
        reasons = reasons + identity_reasons
    if hv or fw in ("explicit", "range", "wildcard"):
        if hv and fw == "wildcard":
            reasons.append("HV text but 14.40 coverage ambiguous")
        elif fw in ("explicit", "range") and SUPPORT_RE.search(text):
            reasons.append("14.40 firmware/support change, no HV claim")
        return "watch", fw, reasons
    return "ignore", fw, reasons


def github_items(source, timeout, per_page=10):
    """Recent releases + commits of a repo as disclosure items."""
    items = []
    repo = source["repo"]
    for kind in ("releases", "commits"):
        url = "https://api.github.com/repos/%s/%s?per_page=%d" % (
            repo, kind, per_page)
        try:
            data = json.loads(fetch(url, timeout))
        except ValueError as exc:
            raise WatchError("bad JSON from %s: %s" % (url, exc)) from exc
        if not isinstance(data, list):
            raise WatchError("unexpected API response from %s" % url)
        for entry in data:
            if kind == "releases":
                title = entry.get("name") or entry.get("tag_name") or ""
                body = entry.get("body") or ""
                date = (entry.get("published_at") or "")[:10]
                link = entry.get("html_url") or source["url"]
                item_id = "release:" + str(entry.get("tag_name"))
            else:
                commit = entry.get("commit") or {}
                title = (commit.get("message") or "").splitlines()[0:1]
                title = title[0] if title else ""
                body = commit.get("message") or ""
                date = ((commit.get("author") or {}).get("date") or "")[:10]
                link = entry.get("html_url") or source["url"]
                item_id = "commit:" + str(entry.get("sha"))[:12]
            items.append({
                "source": source["id"], "tier": source["tier"],
                "confidence": source.get("confidence", "medium"),
                "id": item_id, "title": title, "date": date,
                "url": link, "text": title + "\n" + body})
    return items


def wiki_item(source, timeout):
    """A wiki page as one item; fingerprint covers content hash."""
    text = fetch(source["url"], timeout)
    digest = hashlib.sha256(text.encode("utf-8")).hexdigest()[:12]
    return {"source": source["id"], "tier": source["tier"],
            "confidence": source.get("confidence", "medium"),
            "id": "page:" + digest, "title": source["name"],
            "date": "", "url": source["url"], "text": text}


def load_json(path, what):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        raise WatchError("cannot load %s %s: %s" % (what, path, exc)) from exc


def evaluate(items, state):
    """Classify items, suppress known fingerprints. Pure function."""
    known = set(state.get("known", [])) | set(state.get("acknowledged", []))
    results = []
    for item in items:
        fp = fingerprint(item["source"], item["id"], item["title"])
        verdict, fw, reasons = classify(item["text"], item["tier"])
        identity_verdict, identity_fw, _ = classify_identity(
            item["text"], item["tier"])
        category = ("identity" if identity_verdict != "none"
                    else "vulnerability" if HV_RE.search(item["text"])
                    else "none")
        if identity_verdict != "none" and HV_RE.search(item["text"]):
            category = "vulnerability+identity"
        results.append({
            "fingerprint": fp, "source": item["source"],
            "tier": item["tier"], "confidence": item["confidence"],
            "id": item["id"], "title": item["title"],
            "date": item["date"], "url": item["url"],
            "verdict": verdict, "fw_1440": fw, "reasons": reasons,
            "category": category,
            "identity_verdict": identity_verdict,
            "identity_applicability": identity_fw,
            "duplicate": fp in known})
    fresh = [r for r in results if not r["duplicate"]]
    triggers = [r for r in fresh if r["verdict"] == "trigger"]
    watches = [r for r in fresh if r["verdict"] == "watch"]
    return results, triggers, watches


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="PS5 14.40 hypervisor disclosure watch. "
                    "Exit 0=none, 2=trigger, 3=watch, 1=error.")
    parser.add_argument("--sources", default=str(DEFAULT_SOURCES))
    parser.add_argument("--state", default=str(DEFAULT_STATE))
    parser.add_argument("--from-file", metavar="PATH",
                        help="offline: JSON list of items to classify")
    parser.add_argument("--record", action="store_true",
                        help="append fresh fingerprints to state known[] "
                             "(after manual review; prevents re-alerts)")
    parser.add_argument("--timeout", type=float, default=30.0)
    parser.add_argument("--quiet", action="store_true")
    parser.add_argument("--json", action="store_true")
    args = parser.parse_args(argv)

    try:
        registry = load_json(args.sources, "sources")
        state = load_json(args.state, "state") \
            if Path(args.state).exists() else {"known": [], "acknowledged": []}
        if args.from_file:
            items = load_json(args.from_file, "items")
        else:
            items = []
            warnings = []
            for source in registry["sources"]:
                try:
                    if source["kind"] == "github_repo":
                        items.extend(github_items(source, args.timeout))
                    elif source["kind"] == "wiki_page":
                        items.append(wiki_item(source, args.timeout))
                except WatchError as exc:
                    # Tier-B corroboration sources must not kill the
                    # watch (wiki bot-blocks); tier-A failure is fatal.
                    if source["tier"].startswith("A"):
                        raise
                    warnings.append(str(exc))
        results, triggers, watches = evaluate(items, state)
        if args.from_file:
            warnings = []
    except WatchError as exc:
        if args.json:
            print(json.dumps({"result": "error", "error": str(exc)}))
        else:
            print("ERROR: %s" % exc, file=sys.stderr)
        return 1

    if args.record:
        known = list(state.get("known", []))
        for r in results:
            if r["fingerprint"] not in known:
                known.append(r["fingerprint"])
        state["known"] = known
        Path(args.state).write_text(
            json.dumps(state, indent=2, sort_keys=True) + "\n",
            encoding="utf-8")

    result = {
        "result": "trigger" if triggers else ("watch" if watches else "none"),
        "target_firmware": TARGET_FW,
        "checked_sources": [s["id"] for s in registry["sources"]],
        "items_seen": len(results),
        "duplicates_suppressed": sum(1 for r in results if r["duplicate"]),
        "triggers": triggers, "watches": watches, "warnings": warnings,
        "baseline_modified": False}
    if args.json:
        print(json.dumps(result, indent=2))
    elif triggers or (watches and not args.quiet) or not args.quiet:
        print("HV disclosure watch: %d items, %d duplicates suppressed, "
              "target %s" % (len(results),
                             result["duplicates_suppressed"], TARGET_FW))
        for label, group in (("TRIGGER -- fresh compatibility "
                              "investigation required (verify primary "
                              "source; do not touch console)", triggers),
                             ("WATCH (not trigger)", watches)):
            if group:
                print(label + ":")
                for r in group:
                    print("  [%s %s conf=%s fw14.40=%s category=%s "
                          "identity=%s/%s] %s %s\n    %s\n    %s"
                          % (r["source"], r["date"] or "undated",
                             r["confidence"], r["fw_1440"],
                             r["category"], r["identity_verdict"],
                             r["identity_applicability"], r["id"],
                             r["title"], r["url"], "; ".join(r["reasons"])))
        if not triggers and not watches:
            print("no new HV disclosure affecting 14.40")
    return 2 if triggers else (3 if watches else 0)


if __name__ == "__main__":
    sys.exit(main())
