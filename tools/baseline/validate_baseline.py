#!/usr/bin/env python3
"""Validate the machine-readable PS5 Slim 14.40 privilege baseline.

The baseline (``privilege-matrix.json`` beside this script) records, for
the target console (PS5 Slim, firmware 14.40), which privileges are
``available``, ``separate-experimental``, ``not-claimed`` or ``no``, at
what evidence tier (E0-E4), citing which sources, plus which
firmware/hardware combinations are ``reproduced`` versus merely
``theoretical``.

This validator enforces the invariants that keep the baseline honest,
mirroring ``docs/TRIGGER-WATCH.md`` and ``docs/ps5/FEASIBILITY-14.40.md``:

* ``linux_boot`` / ``hv_escape`` (top level, the matching capabilities,
  and any >=14.00 combination) may only be claimed when complete
  trigger evidence is recorded: ``trigger_evidence.present`` true,
  all five trigger criteria true, and primary ``source_refs`` cited.
  A homebrew entry, payload loader or kstuff/FPKG result is not
  trigger evidence, and a trigger for Slim 14.40 never widens to
  another model or firmware.
* Capability statuses and combination classifications come from fixed
  enums; evidence tiers are E0-E4 and must be consistent with the
  claim (``available`` needs >=E2, ``no``/``not-claimed`` must be E0,
  ``reproduced`` needs >=E2, ``theoretical`` at most E1).
* Every capability and combination cites at least one source, every
  cited source exists, and every source carries an https URL or a
  repo-relative path (checked on disk when the repo root is known).
* The reproduced PS5 Slim 14.40 entry (external porter, exact
  firmware+model) and the required capability rows must be present,
  so the baseline cannot silently lose its anchor evidence.

Exit codes: 0 = valid, 1 = invalid or unreadable. Standard library
only, no network.

Usage:
    python3 tools/baseline/validate_baseline.py [--json] [PATH]
"""

import argparse
import json
import re
import sys
from datetime import date
from pathlib import Path

HERE = Path(__file__).resolve().parent
DEFAULT_MATRIX = HERE / "privilege-matrix.json"
# tools/baseline/validate_baseline.py -> repo root is two levels up.
REPO_ROOT = HERE.parent.parent

SCHEMA_VERSION = 1
TARGET_HARDWARE = "PS5 Slim"
TARGET_FIRMWARE = "14.40"

CAPABILITY_STATUSES = ("available", "separate-experimental",
                       "not-claimed", "no")
COMBINATION_CLASSIFICATIONS = ("reproduced", "theoretical")
EVIDENCE_TIERS = ("E0", "E1", "E2", "E3", "E4")
HARDWARE_MODELS = ("PS5 Slim", "PS5 Phat", "PS5 Pro", "PS5 Slim Digital", "PS5 Pro CFI-7000", "PS5 retail (model unstated)", "PS5 (model unspecified upstream)")
SOURCE_KINDS = ("primary", "reference", "project-doc")

TRIGGER_CRITERIA = (
    "explicit_14_40_slim_coverage",
    "hypervisor_escape_basis",
    "loader_integration_shipped",
    "retail_hardware_evidence",
    "no_downgrade_or_update_requirement",
)

# Capability rows the baseline must always carry. Removing one would
# silently drop a verdict (in particular the linux_boot/hv_escape rows
# that mirror the top-level booleans).
REQUIRED_CAPABILITIES = (
    "webkit_native_execution",
    "kernel_data_read_write",
    "credential_security_flag_patching",
    "unsigned_elf_payload_execution",
    "fpkg_homebrew_signature_bypass",
    "arbitrary_ring0_kernel_code_execution",
    "kernel_text_plaintext_read_write",
    "hypervisor_memory_vmcb_access",
    "hypervisor_escape",
    "bare_metal_control",
    "ps5_linux_loader_support",
    "linux_boot",
)

BOUNDARY_VERDICTS = ("provided", "protected", "documented-unverified")
REQUIRED_BOUNDARY_OPERATIONS = (
    "read_kernel_data", "write_kernel_data_credentials",
    "execute_unsigned_elf_payload", "read_kernel_text_plaintext",
    "write_kernel_text", "execute_arbitrary_ring0_code",
    "access_hypervisor_memory_vmcb", "bare_metal_linux_handoff",
)

FIRMWARE_RE = re.compile(r"^\d+\.\d{2}$")
ID_RE = re.compile(r"^[a-z0-9][a-z0-9._-]*$")


def _is_bool(value):
    return type(value) is bool


def _tier_number(tier):
    return int(tier[1:]) if tier in EVIDENCE_TIERS else None


def _firmware_key(firmware):
    """(major, minor) tuple for a 'NN.NN' firmware string, else None."""
    if not isinstance(firmware, str) or not FIRMWARE_RE.match(firmware):
        return None
    major, minor = firmware.split(".")
    return (int(major), int(minor))


def _check_date(errors, where, value):
    if not isinstance(value, str):
        errors.append(f"{where}: must be an ISO date string")
        return
    try:
        date.fromisoformat(value)
    except ValueError:
        errors.append(f"{where}: {value!r} is not an ISO date (YYYY-MM-DD)")


def _check_source_refs(errors, where, refs, source_ids):
    if not isinstance(refs, list) or not refs:
        errors.append(f"{where}: source_refs must be a non-empty list")
        return
    for ref in refs:
        if not isinstance(ref, str) or ref not in source_ids:
            errors.append(
                f"{where}: source_ref {ref!r} does not match any source id")


def _trigger_state(data, source_by_id):
    """Return (complete, problems) for the recorded trigger evidence.

    Complete means present=true, every criterion true, and at least one
    cited primary source. Anything less cannot support a linux/hv claim.
    """
    problems = []
    trigger = data.get("trigger_evidence")
    if not isinstance(trigger, dict):
        return False, ["trigger_evidence: must be an object"]
    if trigger.get("present") is not True:
        problems.append("trigger_evidence.present is not true")
    criteria = trigger.get("criteria")
    if not isinstance(criteria, dict):
        problems.append("trigger_evidence.criteria must be an object")
    else:
        for name in TRIGGER_CRITERIA:
            if criteria.get(name) is not True:
                problems.append(
                    f"trigger criterion {name!r} is not true")
        for name in criteria:
            if name not in TRIGGER_CRITERIA:
                problems.append(
                    f"trigger_evidence.criteria: unknown criterion {name!r}")
    refs = trigger.get("source_refs")
    if not isinstance(refs, list) or not refs:
        problems.append("trigger_evidence.source_refs must cite the "
                        "primary source(s) verifying the trigger")
    else:
        for ref in refs:
            source = source_by_id.get(ref)
            if source is None:
                problems.append(
                    f"trigger_evidence source_ref {ref!r} is not a source id")
            elif source.get("kind") != "primary" or not str(
                    source.get("url", "")).startswith("https://"):
                problems.append(
                    f"trigger_evidence source {ref!r} is not a primary "
                    "https source; secondary/project sources cannot "
                    "fire the trigger")
    return not problems, problems


def validate_baseline(data, repo_root=None):
    """Return a list of validation error strings (empty means valid).

    ``repo_root``, when given, is used to check that project-doc
    source paths exist on disk. Pass None to validate a document in
    isolation (e.g. a mutated copy in tests).
    """
    errors = []
    if not isinstance(data, dict):
        return ["baseline: top level must be a JSON object"]

    if data.get("schema_version") != SCHEMA_VERSION:
        errors.append(
            f"schema_version: must be {SCHEMA_VERSION}, "
            f"got {data.get('schema_version')!r}")
    if not isinstance(data.get("baseline_id"), str) \
            or not data["baseline_id"]:
        errors.append("baseline_id: must be a non-empty string")
    _check_date(errors, "checked", data.get("checked"))

    target = data.get("target")
    if not isinstance(target, dict):
        errors.append("target: must be an object")
        target = {}
    if target.get("hardware") != TARGET_HARDWARE:
        errors.append(
            f"target.hardware: must be {TARGET_HARDWARE!r}, "
            f"got {target.get('hardware')!r}")
    if target.get("firmware") != TARGET_FIRMWARE:
        errors.append(
            f"target.firmware: must be {TARGET_FIRMWARE!r}, "
            f"got {target.get('firmware')!r}")

    for key in ("linux_boot", "hv_escape"):
        if not _is_bool(data.get(key)):
            errors.append(f"{key}: must be a boolean, got {data.get(key)!r}")
    if data.get("linux_boot") is True and data.get("hv_escape") is not True:
        errors.append(
            "linux_boot=true requires hv_escape=true: Linux boot depends "
            "on the hypervisor escape (docs/ps5/FEASIBILITY-14.40.md)")

    # ---- sources -----------------------------------------------------
    sources = data.get("sources")
    source_by_id = {}
    if not isinstance(sources, list) or not sources:
        errors.append("sources: must be a non-empty list")
        sources = []
    for i, source in enumerate(sources):
        where = f"sources[{i}]"
        if not isinstance(source, dict):
            errors.append(f"{where}: must be an object")
            continue
        sid = source.get("id")
        if not isinstance(sid, str) or not ID_RE.match(sid):
            errors.append(f"{where}.id: must be a slug, got {sid!r}")
            continue
        where = f"source {sid!r}"
        if sid in source_by_id:
            errors.append(f"{where}: duplicate source id")
        source_by_id[sid] = source
        if not isinstance(source.get("title"), str) or not source["title"]:
            errors.append(f"{where}: title must be a non-empty string")
        if source.get("kind") not in SOURCE_KINDS:
            errors.append(
                f"{where}: kind must be one of {SOURCE_KINDS}, "
                f"got {source.get('kind')!r}")
        url, path = source.get("url"), source.get("path")
        if url is not None and not (isinstance(url, str)
                                    and url.startswith("https://")):
            errors.append(f"{where}: url must be an https URL")
        if path is not None:
            if not isinstance(path, str) or not path \
                    or Path(path).is_absolute() or ".." in Path(path).parts:
                errors.append(
                    f"{where}: path must be a repo-relative path")
            elif repo_root is not None \
                    and not (Path(repo_root) / path).is_file():
                errors.append(
                    f"{where}: path {path!r} does not exist in the repo")
        if not url and not path:
            errors.append(f"{where}: must carry an https url or a path")
        _check_date(errors, f"{where}.accessed", source.get("accessed"))
    source_ids = set(source_by_id)

    # ---- trigger evidence --------------------------------------------
    trigger_complete, trigger_problems = _trigger_state(data, source_by_id)
    trigger = data.get("trigger_evidence")
    if isinstance(trigger, dict):
        _check_date(errors, "trigger_evidence.checked",
                    trigger.get("checked"))
        if trigger.get("present") is True and not trigger_complete:
            errors.append(
                "trigger_evidence.present=true but trigger evidence is "
                "incomplete: " + "; ".join(trigger_problems))

    def require_trigger(where):
        if not trigger_complete:
            errors.append(
                f"{where}: linux/hv claim without complete trigger "
                "evidence (" + "; ".join(trigger_problems) + "). See "
                "docs/TRIGGER-WATCH.md; a homebrew entry or kstuff/FPKG "
                "result does not fire the trigger.")

    if data.get("linux_boot") is True:
        require_trigger("linux_boot")
    if data.get("hv_escape") is True:
        require_trigger("hv_escape")

    # ---- capabilities --------------------------------------------------
    capabilities = data.get("capabilities")
    capability_by_id = {}
    if not isinstance(capabilities, list) or not capabilities:
        errors.append("capabilities: must be a non-empty list")
        capabilities = []
    for i, cap in enumerate(capabilities):
        where = f"capabilities[{i}]"
        if not isinstance(cap, dict):
            errors.append(f"{where}: must be an object")
            continue
        cid = cap.get("id")
        if not isinstance(cid, str) or not ID_RE.match(cid):
            errors.append(f"{where}.id: must be a slug, got {cid!r}")
            continue
        where = f"capability {cid!r}"
        if cid in capability_by_id:
            errors.append(f"{where}: duplicate capability id")
        capability_by_id[cid] = cap
        if not isinstance(cap.get("label"), str) or not cap["label"]:
            errors.append(f"{where}: label must be a non-empty string")
        status = cap.get("status")
        if status not in CAPABILITY_STATUSES:
            errors.append(
                f"{where}: status must be one of {CAPABILITY_STATUSES}, "
                f"got {status!r}")
        tier = cap.get("evidence_tier")
        tier_no = _tier_number(tier)
        if tier_no is None:
            errors.append(
                f"{where}: evidence_tier must be one of "
                f"{EVIDENCE_TIERS}, got {tier!r}")
        elif status == "available" and tier_no < 2:
            errors.append(
                f"{where}: status 'available' requires evidence tier "
                f">=E2 (exact firmware+model end-to-end), got {tier}")
        elif status == "separate-experimental" and tier_no < 1:
            errors.append(
                f"{where}: status 'separate-experimental' requires "
                f"evidence tier >=E1, got {tier}")
        elif status in ("not-claimed", "no") and tier_no != 0:
            errors.append(
                f"{where}: status {status!r} must carry tier E0 (no "
                f"demonstrated capability), got {tier}")
        scope = cap.get("scope")
        if not isinstance(scope, dict) \
                or scope.get("hardware") != TARGET_HARDWARE \
                or scope.get("firmware") != TARGET_FIRMWARE:
            errors.append(
                f"{where}: scope must be exactly {TARGET_HARDWARE} "
                f"{TARGET_FIRMWARE}; capabilities are not widened to "
                "other models/firmwares")
        _check_source_refs(errors, where, cap.get("source_refs"), source_ids)

    for cid in REQUIRED_CAPABILITIES:
        if cid not in capability_by_id:
            errors.append(f"capabilities: required row {cid!r} is missing")

    # Top-level booleans and their capability rows must agree, and a
    # positive row needs the same trigger evidence as the boolean.
    for key, cid in (("linux_boot", "linux_boot"),
                     ("hv_escape", "hypervisor_escape")):
        cap = capability_by_id.get(cid)
        if cap is None:
            continue
        claimed = cap.get("status") in ("available",
                                        "separate-experimental")
        if claimed:
            require_trigger(f"capability {cid!r} "
                            f"(status {cap.get('status')!r})")
        if _is_bool(data.get(key)) and claimed != data[key]:
            errors.append(
                f"{key}={data[key]} disagrees with capability {cid!r} "
                f"status {cap.get('status')!r}")


    # ---- boundary operations -------------------------------------------
    # Kernel data R/W + payload execution (provided) must never be
    # recorded as crossing kernel-text/XOM or hypervisor protections.
    ops = data.get("boundary_operations")
    if not isinstance(ops, list) or not ops:
        errors.append("boundary_operations: must be a non-empty list")
        ops = []
    op_ids = set()
    for i, op in enumerate(ops):
        where = f"boundary_operations[{i}]"
        if not isinstance(op, dict):
            errors.append(f"{where}: must be an object"); continue
        oid = op.get("id")
        if not isinstance(oid, str) or not ID_RE.match(oid):
            errors.append(f"{where}.id: must be a slug"); continue
        where = f"boundary operation {oid!r}"
        if oid in op_ids: errors.append(f"{where}: duplicate id")
        op_ids.add(oid)
        verdict = op.get("verdict")
        if verdict not in BOUNDARY_VERDICTS:
            errors.append(f"{where}: verdict must be one of {BOUNDARY_VERDICTS}")
        tier_no = _tier_number(op.get("evidence_tier"))
        if tier_no is None:
            errors.append(f"{where}: evidence_tier must be E0-E4")
        elif verdict == "provided" and tier_no < 2:
            errors.append(f"{where}: 'provided' requires >=E2")
        elif verdict == "protected" and tier_no != 0:
            errors.append(f"{where}: 'protected' must carry E0")
        elif verdict == "documented-unverified" and tier_no > 1:
            errors.append(f"{where}: 'documented-unverified' at most E1")
        cap = capability_by_id.get(op.get("capability_ref"))
        if cap is None:
            errors.append(f"{where}: capability_ref {op.get('capability_ref')!r} unknown")
        elif verdict == "provided" and cap.get("status") not in ("available", "separate-experimental"):
            errors.append(f"{where}: provided but capability {cap.get('id')!r} is {cap.get('status')!r}")
        elif verdict == "protected" and cap.get("status") not in ("no", "not-claimed") and not trigger_complete:
            errors.append(f"{where}: protected but capability {cap.get('id')!r} is {cap.get('status')!r}; crossing a protected boundary needs trigger evidence")
        if not isinstance(op.get("enforcing_layer"), str) or not op["enforcing_layer"]:
            errors.append(f"{where}: enforcing_layer required")
        if not isinstance(op.get("safe_validation"), str) or "Offline" not in op["safe_validation"]:
            errors.append(f"{where}: safe_validation must describe offline validation")
        _check_source_refs(errors, where, op.get("source_refs"), source_ids)
    for oid in REQUIRED_BOUNDARY_OPERATIONS:
        if oid not in op_ids:
            errors.append(f"boundary_operations: required row {oid!r} missing")
    mins = data.get("minimum_linux_capabilities")
    if not isinstance(mins, list) or not mins:
        errors.append("minimum_linux_capabilities: must be a non-empty list")
    else:
        orders = [m.get("order") for m in mins if isinstance(m, dict)]
        if orders != list(range(1, len(mins) + 1)):
            errors.append("minimum_linux_capabilities: order must be 1..n")
        for m in mins:
            if isinstance(m, dict) and m.get("capability_ref") not in capability_by_id:
                errors.append(f"minimum_linux_capabilities: unknown capability_ref {m.get('capability_ref')!r}")
            if isinstance(m, dict) and m.get("status") not in ("missing", "present"):
                errors.append("minimum_linux_capabilities: status missing/present")

    # ---- combinations --------------------------------------------------
    combinations = data.get("combinations")
    combination_ids = set()
    if not isinstance(combinations, list) or not combinations:
        errors.append("combinations: must be a non-empty list")
        combinations = []
    slim_1440_reproduced = False
    slim_1440_linux = False
    for i, combo in enumerate(combinations):
        where = f"combinations[{i}]"
        if not isinstance(combo, dict):
            errors.append(f"{where}: must be an object")
            continue
        cid = combo.get("id")
        if not isinstance(cid, str) or not ID_RE.match(cid):
            errors.append(f"{where}.id: must be a slug, got {cid!r}")
            continue
        where = f"combination {cid!r}"
        if cid in combination_ids:
            errors.append(f"{where}: duplicate combination id")
        combination_ids.add(cid)
        hardware = combo.get("hardware")
        if hardware not in HARDWARE_MODELS:
            errors.append(
                f"{where}: hardware must be one of {HARDWARE_MODELS}, "
                f"got {hardware!r}")
        firmware = combo.get("firmware")
        fw_key = _firmware_key(firmware)
        if fw_key is None:
            errors.append(
                f"{where}: firmware must be an exact 'NN.NN' string "
                f"(never '14.xx'), got {firmware!r}")
        if not isinstance(combo.get("subject"), str) or not combo["subject"]:
            errors.append(f"{where}: subject must be a non-empty string")
        classification = combo.get("classification")
        if classification not in COMBINATION_CLASSIFICATIONS:
            errors.append(
                f"{where}: classification must be one of "
                f"{COMBINATION_CLASSIFICATIONS}, got {classification!r}")
        tier = combo.get("evidence_tier")
        tier_no = _tier_number(tier)
        if tier_no is None:
            errors.append(
                f"{where}: evidence_tier must be one of "
                f"{EVIDENCE_TIERS}, got {tier!r}")
        elif classification == "reproduced" and tier_no < 2:
            errors.append(
                f"{where}: 'reproduced' requires evidence tier >=E2 "
                f"(exact firmware+model end-to-end), got {tier}")
        elif classification == "theoretical" and tier_no > 1:
            errors.append(
                f"{where}: 'theoretical' may carry at most tier E1 "
                f"(listing/claim only); >=E2 evidence means reproduced, "
                f"got {tier}")
        for key in ("linux_boot", "hv_escape"):
            if not _is_bool(combo.get(key)):
                errors.append(
                    f"{where}.{key}: must be a boolean, "
                    f"got {combo.get(key)!r}")
        if combo.get("linux_boot") is True \
                and combo.get("hv_escape") is not True:
            errors.append(
                f"{where}: linux_boot=true requires hv_escape=true")
        if classification == "theoretical" and (
                combo.get("linux_boot") is True
                or combo.get("hv_escape") is True):
            errors.append(
                f"{where}: a theoretical combination cannot claim "
                "linux_boot/hv_escape true")
        # Any >=14.00 linux/hv claim needs the trigger, and the trigger
        # only ever covers the exact target: Slim 14.40. Supported
        # <=13.60 contrast rows are upstream facts, not trigger claims.
        if fw_key is not None and fw_key >= (14, 0) and (
                combo.get("linux_boot") is True
                or combo.get("hv_escape") is True):
            if hardware != TARGET_HARDWARE or firmware != TARGET_FIRMWARE:
                errors.append(
                    f"{where}: linux/hv claim for {hardware} {firmware} "
                    "widens beyond the trigger scope (PS5 Slim 14.40 "
                    "only); record it in a separate baseline")
            else:
                require_trigger(where)
        _check_source_refs(errors, where, combo.get("source_refs"),
                           source_ids)
        if hardware == TARGET_HARDWARE and firmware == TARGET_FIRMWARE:
            if classification == "reproduced":
                slim_1440_reproduced = True
            if combo.get("subject") == "linux_boot":
                slim_1440_linux = True
                if _is_bool(data.get("linux_boot")) \
                        and combo.get("linux_boot") != data["linux_boot"]:
                    errors.append(
                        f"{where}: linux_boot disagrees with the "
                        "top-level linux_boot claim")

    if not slim_1440_reproduced:
        errors.append(
            "combinations: missing the reproduced PS5 Slim 14.40 entry "
            "(external porter end-to-end evidence anchors this baseline)")
    if not slim_1440_linux:
        errors.append(
            "combinations: missing the PS5 Slim 14.40 linux_boot "
            "combination row")

    return errors


def load_baseline(path):
    with open(path, encoding="utf-8") as fh:
        return json.load(fh)


def main(argv=None):
    parser = argparse.ArgumentParser(
        description="Validate the PS5 Slim 14.40 privilege baseline.")
    parser.add_argument("path", nargs="?", default=str(DEFAULT_MATRIX),
                        help="matrix JSON to validate "
                             "(default: privilege-matrix.json beside "
                             "this script)")
    parser.add_argument("--json", action="store_true",
                        help="print a machine-readable result")
    args = parser.parse_args(argv)

    path = Path(args.path)
    try:
        data = load_baseline(path)
    except (OSError, json.JSONDecodeError) as exc:
        errors = [f"cannot read {path}: {exc}"]
        if args.json:
            print(json.dumps({"valid": False, "path": str(path),
                              "errors": errors}, indent=2))
        else:
            print(f"INVALID {path}")
            for error in errors:
                print(f"  - {error}")
        return 1

    # Only check project-doc paths against this repo when validating a
    # file inside it; a copy elsewhere is validated in isolation.
    try:
        path.resolve().relative_to(REPO_ROOT.resolve())
        repo_root = REPO_ROOT
    except ValueError:
        repo_root = None
    errors = validate_baseline(data, repo_root=repo_root)

    if args.json:
        print(json.dumps({"valid": not errors, "path": str(path),
                          "errors": errors}, indent=2))
    elif errors:
        print(f"INVALID {path} ({len(errors)} error(s))")
        for error in errors:
            print(f"  - {error}")
    else:
        print(f"OK {path}: baseline valid "
              f"(linux_boot={data.get('linux_boot')}, "
              f"hv_escape={data.get('hv_escape')}, "
              f"{len(data.get('capabilities', []))} capabilities, "
              f"{len(data.get('combinations', []))} combinations, "
              f"{len(data.get('sources', []))} sources)")
    return 0 if not errors else 1


if __name__ == "__main__":
    sys.exit(main())
