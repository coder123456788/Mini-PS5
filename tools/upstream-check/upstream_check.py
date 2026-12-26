#!/usr/bin/env python3
"""Watch upstream ps5-linux READMEs for a 14.40 / >=14.00 support signal.

Primary source (documented in docs/TRIGGER-WATCH.md, checked 2026-12-26):
  ps5-linux/ps5-linux-loader -- selected firmwares up to 13.60,
  FAQ answers support for >=14.00 with "No", 14.40 not listed.
Secondary source (documented in docs/BOOT-MEDIA.md):
  ps5-linux/ps5-linux-patches -- kernel patch set; no firmware list,
  scanned only for an explicit non-negated 14.xx mention.

This tool only reads public README text and compares it with the
checked-in baseline.json. It contains no exploit or boot instructions,
sends no notifications, and collects no personal data. Exit 2 means
"possible trigger -- verify manually against docs/TRIGGER-WATCH.md",
never "support is proven" and never a reason to update a console.

Exit codes:
  0  no trigger/watch (acknowledged signals are suppressed)
  2  trigger signal: exact 14.40 newly listed for phat_slim
  3  watch: other >=14.00, wildcard, FAQ change, patches mention
  1  error: fetch failure, unreadable file, or unparseable README

Python 3 standard library only.
"""

import argparse
import json
import re
import sys
import urllib.error
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_BASELINE = HERE / "baseline.json"
USER_AGENT = "mini-ps5-upstream-check/1.0 (public README watcher)"

VERSION_RE = re.compile(r"\b(\d{1,2})\.(\d{2})\b")
WILDCARD_14_RE = re.compile(r"\b14\.(?:xx|x)\b", re.IGNORECASE)
GE_14_RE = re.compile(r">=\s*14\.00\b")
NEGATION_RE = re.compile(
    r"\b(not supported|unsupported|will not|won't|no support|"
    r"not be supported|may be added|in the future|not listed)\b",
    re.IGNORECASE,
)
PATCHES_14_RE = re.compile(r"\b14\.\d{2}\b|>=\s*14(?:\.00)?\b|\b14\.(?:xx|x)\b",
                           re.IGNORECASE)


class CheckError(Exception):
    """Fetch or parse failure -> exit 1."""


def version_key(version):
    major, minor = version.split(".")
    return (int(major), int(minor))


def sort_versions(versions):
    return sorted(set(versions), key=version_key)


def fetch(url, timeout):
    request = urllib.request.Request(url, headers={"User-Agent": USER_AGENT})
    try:
        with urllib.request.urlopen(request, timeout=timeout) as response:
            charset = response.headers.get_content_charset() or "utf-8"
            return response.read().decode(charset, errors="replace")
    except (urllib.error.URLError, OSError, ValueError) as exc:
        raise CheckError("fetch failed for %s: %s" % (url, exc)) from exc


def read_file(path):
    try:
        return Path(path).read_text(encoding="utf-8", errors="replace")
    except OSError as exc:
        raise CheckError("cannot read %s: %s" % (path, exc)) from exc


def firmware_section(text):
    """Return the loader README's firmware-support section, or raise.

    Scoping to this section is what stops the FAQ's ">=14.00 ... No"
    and version numbers elsewhere in the README from looking like
    supported firmwares.
    """
    lines = text.splitlines()
    start = None
    for i, line in enumerate(lines):
        if re.match(r"^#{2,3}\s+.*firmware", line, re.IGNORECASE):
            start = i
            break
        if "supported on the following firmwares" in line.lower():
            start = i
            break
    if start is None:
        raise CheckError(
            "no firmware-support section found (README layout changed?)")
    end = len(lines)
    for i in range(start + 1, len(lines)):
        if re.match(r"^##\s+", lines[i]):
            end = i
            break
    return lines[start:end]


def parse_supported(text):
    """Parse {model: [versions]} plus wildcard/>= signals from a README.

    Only bullet/table lines inside the firmware section count, and
    negated lines ("not supported", "may be added in the future", ...)
    are skipped.
    """
    supported = {"phat_slim": [], "pro": [], "unspecified": []}
    signals = []
    model = "unspecified"
    for line in firmware_section(text):
        low = line.lower()
        if "pro" in low and ("ps5 pro" in low or low.strip().startswith("**ps5 pro")):
            model = "pro"
        elif "slim" in low or "phat" in low:
            model = "phat_slim"
        stripped = line.strip()
        if not (stripped.startswith(("-", "*", "|"))):
            continue
        if NEGATION_RE.search(line):
            continue
        for major, minor in VERSION_RE.findall(line):
            supported[model].append("%s.%s" % (major, minor))
        if WILDCARD_14_RE.search(line):
            signals.append("14.xx listed in supported section: %s" % stripped)
        if GE_14_RE.search(line):
            signals.append(">=14.00 listed in supported section: %s" % stripped)
    supported = {k: sort_versions(v) for k, v in supported.items()}
    if not any(supported.values()) and not signals:
        raise CheckError(
            "firmware section found but no supported versions parsed "
            "(README layout changed?)")
    return supported, signals


def parse_faq_ge_14_00(text):
    """Return 'no', 'changed', or 'absent' for the >=14.00 FAQ answer."""
    match = re.search(r">=\s*14\.00[^\n]*\n(?:[^\n]*\n){0,2}?\s*-?\s*A:\s*([^\n]*)",
                      text)
    if not match:
        # A >=14.00 mention with an explicit negative nearby still counts.
        if re.search(r">=\s*14\.00[^\n]*\n[^\n]*\bNo\b", text):
            return "no"
        return "absent"
    answer = match.group(1).strip().lower()
    if answer.startswith("no"):
        return "no"
    return "changed"


def patches_signals(text):
    """Non-negated explicit 14.xx mentions in the patches README."""
    found = []
    for line in text.splitlines():
        if PATCHES_14_RE.search(line) and not NEGATION_RE.search(line):
            found.append(line.strip())
    return found


def compare(baseline, supported, signals, faq, patch_hits):
    """Return (trigger_reasons, watch_reasons, diff_lines).

    Trigger = exact 14.40 newly added for phat_slim and not
    acknowledged in baseline. Everything else >=14.00 is watch.
    Acknowledged entries (baseline["acknowledged"]) suppress
    repeat alerts after manual verification.
    """
    reasons, watch, diff = [], [], []
    ack = baseline.get("acknowledged", {})
    ack_versions = set(ack.get("supported", []))
    ack_patches = set(ack.get("patches_hits", []))
    base_supported = baseline["loader"]["supported"]
    for model in sorted(set(base_supported) | set(supported)):
        before = set(base_supported.get(model, []))
        after = set(supported.get(model, []))
        added = sort_versions(after - before)
        removed = sort_versions(before - after)
        if added:
            diff.append("%s: added %s" % (model, ", ".join(added)))
        if removed:
            diff.append("%s: removed %s" % (model, ", ".join(removed)))
        for version in added:
            if version_key(version) >= (14, 0) and version not in ack_versions:
                if model == "phat_slim" and version == "14.40":
                    reasons.append("phat_slim newly lists 14.40 as supported")
                else:
                    watch.append("%s lists %s as supported (>=14.00, watch)"
                                 % (model, version))
    watch.extend(signals)
    base_faq = baseline["loader"].get("faq_ge_14_00", "no")
    if faq != base_faq:
        diff.append("FAQ >=14.00 answer: %s -> %s" % (base_faq, faq))
        watch.append("FAQ '>=14.00 supported?' answer changed from %r to %r"
                     % (base_faq, faq))
    for hit in patch_hits:
        if hit not in ack_patches:
            watch.append("patches README mentions 14.xx: %s" % hit)
    return reasons, watch, diff


def load_baseline(path):
    try:
        return json.loads(Path(path).read_text(encoding="utf-8"))
    except (OSError, ValueError) as exc:
        raise CheckError("cannot load baseline %s: %s" % (path, exc)) from exc


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Check ps5-linux upstream READMEs against baseline.json. "
                    "Exit 0=none, 2=trigger, 3=watch, 1=error.")
    parser.add_argument("--from-file", metavar="PATH",
                        help="read loader README from a local file (offline)")
    parser.add_argument("--patches-from-file", metavar="PATH",
                        help="read patches README from a local file (offline)")
    parser.add_argument("--baseline", metavar="PATH", default=str(DEFAULT_BASELINE),
                        help="baseline JSON (default: alongside this script)")
    parser.add_argument("--url", metavar="URL",
                        help="override loader README URL")
    parser.add_argument("--patches-url", metavar="URL",
                        help="override patches README URL")
    parser.add_argument("--no-patches", action="store_true",
                        help="skip the secondary patches README check")
    parser.add_argument("--strict", action="store_true",
                        help="treat a patches fetch failure as exit 1 "
                             "(default: warning only; loader is primary)")
    parser.add_argument("--timeout", type=float, default=30.0,
                        help="fetch timeout in seconds (default 30)")
    parser.add_argument("--quiet", action="store_true",
                        help="print only on trigger or error (for cron)")
    parser.add_argument("--json", action="store_true",
                        help="print a JSON result object")
    parser.add_argument("--hv", action="store_true",
                        help="also run the HV disclosure watch "
                             "(hv_watch.py); exit code is the more "
                             "severe of the two")
    args = parser.parse_args(argv)

    try:
        baseline = load_baseline(args.baseline)
        loader_url = args.url or baseline["loader"]["readme_url"]
        patches_url = args.patches_url or baseline["patches"]["readme_url"]

        loader_text = (read_file(args.from_file) if args.from_file
                       else fetch(loader_url, args.timeout))
        if not loader_text.strip():
            raise CheckError("loader README is empty")
        supported, signals = parse_supported(loader_text)
        faq = parse_faq_ge_14_00(loader_text)

        patch_hits = []
        warnings = []
        if not args.no_patches:
            try:
                patches_text = (read_file(args.patches_from_file)
                                if args.patches_from_file
                                else fetch(patches_url, args.timeout))
                patch_hits = patches_signals(patches_text)
            except CheckError as exc:
                if args.strict or args.patches_from_file:
                    raise
                warnings.append(str(exc))

        reasons, watch, diff = compare(baseline, supported, signals, faq, patch_hits)
    except CheckError as exc:
        if args.json:
            print(json.dumps({"result": "error", "error": str(exc)}))
        else:
            print("ERROR: %s" % exc, file=sys.stderr)
        return 1

    all_versions = sort_versions(
        v for versions in supported.values() for v in versions)
    result = {
        "result": "trigger" if reasons else ("watch" if watch else "no-trigger"),
        "baseline_checked": baseline.get("checked"),
        "supported": supported,
        "max_supported": all_versions[-1] if all_versions else None,
        "faq_ge_14_00": faq,
        "diff": diff,
        "trigger_reasons": reasons,
        "watch_reasons": watch,
        "warnings": warnings,
    }
    if args.json:
        print(json.dumps(result, indent=2))
    elif reasons or watch or not args.quiet:
        print("baseline: checked %s, max supported %s, 14.40 supported: no"
              % (baseline.get("checked"),
                 baseline["loader"].get("max_supported")))
        print("current:  max supported %s, FAQ >=14.00: %s"
              % (result["max_supported"], faq))
        for model in sorted(supported):
            if supported[model]:
                print("  %s: %s" % (model, ", ".join(supported[model])))
        if diff:
            print("diff vs baseline:")
            for line in diff:
                print("  %s" % line)
        else:
            print("diff vs baseline: none")
        for warning in warnings:
            print("warning: %s" % warning, file=sys.stderr)
        if reasons:
            print("TRIGGER SIGNAL -- verify manually against "
                  "docs/TRIGGER-WATCH.md before acting:")
            for reason in reasons:
                print("  %s" % reason)
        if watch:
            print("WATCH (not trigger):")
            for reason in watch:
                print("  %s" % reason)
        if not reasons and not watch:
            print("no trigger: 14.40 / >=14.00 support has not appeared")
    code = 2 if reasons else (3 if watch else 0)
    if args.hv:
        import hv_watch
        hv_code = hv_watch.main(
            (["--quiet"] if args.quiet else [])
            + (["--json"] if args.json else []))
        # severity: trigger(2) > watch(3) > none(0); error(1) surfaces
        # only when nothing more severe fired
        if hv_code == 2 or code == 2:
            return 2
        if hv_code == 3 or code == 3:
            return 3
        if hv_code == 1:
            return 1
    return code


if __name__ == "__main__":
    sys.exit(main())
