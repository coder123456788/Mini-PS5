#!/usr/bin/env python3
"""Render the kernel privilege boundary report from the matrix.

Offline, stdlib only. Exit 0 = rendered, 1 = invalid matrix.
Usage: python3 tools/baseline/boundary_report.py [--check] [PATH]
"""
import argparse, json, sys
from pathlib import Path
HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from validate_baseline import validate_baseline, load_baseline

def render(data):
    lines = ["# Kernel privilege boundary — PS5 Slim 14.40 (generated)",
             "", f"linux_boot={data['linux_boot']} hv_escape={data['hv_escape']}",
             "", "| Operation | Verdict | Enforcing layer | Tier |",
             "|---|---|---|---|"]
    for op in data["boundary_operations"]:
        lines.append(f"| {op['label']} | {op['verdict']} | "
                     f"{op['enforcing_layer']} | {op['evidence_tier']} |")
    lines += ["", "## Minimum capabilities for Linux boot", ""]
    for m in data["minimum_linux_capabilities"]:
        lines.append(f"{m['order']}. {m['label']} — {m['status']}")
    lines += ["", "Data R/W and payload execution do not cross "
              "kernel-text/XOM or hypervisor protections.", ""]
    return "\n".join(lines)

def main(argv=None):
    ap = argparse.ArgumentParser()
    ap.add_argument("path", nargs="?", default=str(HERE / "privilege-matrix.json"))
    ap.add_argument("--check", action="store_true", help="validate only")
    a = ap.parse_args(argv)
    try:
        data = load_baseline(a.path)
    except (OSError, json.JSONDecodeError) as e:
        print(f"INVALID: {e}"); return 1
    errors = validate_baseline(data)
    if errors:
        print("INVALID"); [print(f"  - {e}") for e in errors]; return 1
    if not a.check:
        print(render(data))
    else:
        provided = sum(o["verdict"] == "provided" for o in data["boundary_operations"])
        protected = sum(o["verdict"] == "protected" for o in data["boundary_operations"])
        print(f"OK boundary: {provided} provided, {protected} protected, "
              f"linux_boot={data['linux_boot']}")
    return 0

if __name__ == "__main__":
    sys.exit(main())
