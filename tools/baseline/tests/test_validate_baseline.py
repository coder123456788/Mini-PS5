#!/usr/bin/env python3
"""Offline tests for validate_baseline.py. No network is used.

Run from anywhere:
    python3 -m unittest discover -s tools/baseline/tests -v
or:
    python3 tools/baseline/tests/test_validate_baseline.py
"""

import copy
import importlib.util
import json
import subprocess
import sys
import tempfile
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOL_DIR = HERE.parent
REPO_ROOT = TOOL_DIR.parent.parent
SCRIPT = TOOL_DIR / "validate_baseline.py"
MATRIX = TOOL_DIR / "privilege-matrix.json"

spec = importlib.util.spec_from_file_location("validate_baseline", SCRIPT)
validate_baseline = importlib.util.module_from_spec(spec)
spec.loader.exec_module(validate_baseline)


def shipped():
    return json.loads(MATRIX.read_text(encoding="utf-8"))


def capability(data, cid):
    return next(c for c in data["capabilities"] if c["id"] == cid)


def combination(data, cid):
    return next(c for c in data["combinations"] if c["id"] == cid)


def run_cli(*args):
    return subprocess.run(
        [sys.executable, str(SCRIPT)] + list(args),
        capture_output=True, text=True, timeout=60)


class ShippedBaselineTests(unittest.TestCase):
    def test_shipped_matrix_is_valid(self):
        errors = validate_baseline.validate_baseline(
            shipped(), repo_root=REPO_ROOT)
        self.assertEqual(errors, [])

    def test_shipped_claims_are_false(self):
        data = shipped()
        self.assertIs(data["linux_boot"], False)
        self.assertIs(data["hv_escape"], False)
        self.assertIs(data["trigger_evidence"]["present"], False)
        self.assertEqual(capability(data, "linux_boot")["status"], "no")
        self.assertEqual(
            capability(data, "hypervisor_escape")["status"], "no")

    def test_statuses_and_classifications_use_enums(self):
        data = shipped()
        for cap in data["capabilities"]:
            self.assertIn(cap["status"],
                          validate_baseline.CAPABILITY_STATUSES)
            self.assertIn(cap["evidence_tier"],
                          validate_baseline.EVIDENCE_TIERS)
            self.assertTrue(cap["source_refs"])
        for combo in data["combinations"]:
            self.assertIn(combo["classification"],
                          validate_baseline.COMBINATION_CLASSIFICATIONS)
            self.assertTrue(combo["source_refs"])

    def test_slim_1440_reproduced_entry_present(self):
        data = shipped()
        reproduced = [c for c in data["combinations"]
                      if c["hardware"] == "PS5 Slim"
                      and c["firmware"] == "14.40"
                      and c["classification"] == "reproduced"]
        self.assertTrue(reproduced)
        for combo in reproduced:
            self.assertIs(combo["linux_boot"], False)
            self.assertIs(combo["hv_escape"], False)

    def test_separate_experimental_is_not_available(self):
        data = shipped()
        self.assertEqual(
            capability(data, "fpkg_homebrew_signature_bypass")["status"],
            "separate-experimental")
        self.assertEqual(
            capability(data, "arbitrary_ring0_kernel_code_execution")
            ["status"], "not-claimed")

    def test_cli_accepts_shipped_matrix(self):
        proc = run_cli()
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        self.assertIn("OK", proc.stdout)

    def test_cli_json_output(self):
        proc = run_cli("--json", str(MATRIX))
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        result = json.loads(proc.stdout)
        self.assertTrue(result["valid"])
        self.assertEqual(result["errors"], [])


class TriggerInvariantTests(unittest.TestCase):
    """No linux/hv claim may become true without trigger evidence."""

    def assert_invalid(self, data, needle):
        errors = validate_baseline.validate_baseline(data)
        self.assertTrue(errors, "expected validation errors")
        self.assertTrue(
            any(needle in e for e in errors),
            f"expected an error containing {needle!r}, got {errors}")

    def test_linux_boot_true_without_trigger_fails(self):
        data = shipped()
        data["linux_boot"] = True
        data["hv_escape"] = True
        self.assert_invalid(data, "without complete trigger evidence")

    def test_hv_escape_true_without_trigger_fails(self):
        data = shipped()
        data["hv_escape"] = True
        self.assert_invalid(data, "without complete trigger evidence")

    def test_linux_capability_available_without_trigger_fails(self):
        data = shipped()
        cap = capability(data, "linux_boot")
        cap["status"] = "available"
        cap["evidence_tier"] = "E3"
        self.assert_invalid(data, "without complete trigger evidence")

    def test_slim_1440_linux_combination_true_without_trigger_fails(self):
        data = shipped()
        combo = combination(data, "slim-14.40-linux-boot")
        combo["classification"] = "reproduced"
        combo["evidence_tier"] = "E3"
        combo["linux_boot"] = True
        combo["hv_escape"] = True
        self.assert_invalid(data, "without complete trigger evidence")

    def test_trigger_present_but_criterion_missing_fails(self):
        data = shipped()
        data["linux_boot"] = True
        data["hv_escape"] = True
        trigger = data["trigger_evidence"]
        trigger["present"] = True
        for name in trigger["criteria"]:
            trigger["criteria"][name] = True
        trigger["criteria"]["retail_hardware_evidence"] = False
        trigger["source_refs"] = ["ps5-linux-loader"]
        self.assert_invalid(data, "retail_hardware_evidence")

    def test_trigger_without_primary_source_fails(self):
        data = shipped()
        data["linux_boot"] = True
        data["hv_escape"] = True
        trigger = data["trigger_evidence"]
        trigger["present"] = True
        for name in trigger["criteria"]:
            trigger["criteria"][name] = True
        trigger["source_refs"] = ["project-trigger-watch"]
        self.assert_invalid(data, "not a primary")

    def test_trigger_claim_widened_to_phat_fails(self):
        data = self._fully_triggered()
        combo = combination(data, "phat-14.40-elnino-entry")
        combo["classification"] = "reproduced"
        combo["evidence_tier"] = "E3"
        combo["linux_boot"] = True
        combo["hv_escape"] = True
        self.assert_invalid(data, "widens beyond the trigger scope")

    def test_linux_without_hv_fails(self):
        data = shipped()
        data["linux_boot"] = True
        self.assert_invalid(data, "requires hv_escape=true")

    def test_complete_trigger_scenario_passes(self):
        # The validator is not hardcoded to false: a future baseline
        # with complete trigger evidence and consistent rows validates.
        errors = validate_baseline.validate_baseline(
            self._fully_triggered(), repo_root=REPO_ROOT)
        self.assertEqual(errors, [])

    def _fully_triggered(self):
        data = shipped()
        data["linux_boot"] = True
        data["hv_escape"] = True
        trigger = data["trigger_evidence"]
        trigger["present"] = True
        for name in trigger["criteria"]:
            trigger["criteria"][name] = True
        trigger["source_refs"] = ["ps5-linux-loader"]
        for cid in ("linux_boot", "hypervisor_escape"):
            cap = capability(data, cid)
            cap["status"] = "available"
            cap["evidence_tier"] = "E3"
        combo = combination(data, "slim-14.40-linux-boot")
        combo["classification"] = "reproduced"
        combo["evidence_tier"] = "E3"
        combo["linux_boot"] = True
        combo["hv_escape"] = True
        return data


class SchemaInvariantTests(unittest.TestCase):
    def assert_invalid(self, data, needle):
        errors = validate_baseline.validate_baseline(data)
        self.assertTrue(errors, "expected validation errors")
        self.assertTrue(
            any(needle in e for e in errors),
            f"expected an error containing {needle!r}, got {errors}")

    def test_unknown_status_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["status"] = "yes"
        self.assert_invalid(data, "status must be one of")

    def test_unknown_classification_fails(self):
        data = shipped()
        combination(data, "slim-14.40-linux-boot")["classification"] = \
            "supported"
        self.assert_invalid(data, "classification must be one of")

    def test_unknown_evidence_tier_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["evidence_tier"] = "E9"
        self.assert_invalid(data, "evidence_tier must be one of")

    def test_available_with_weak_tier_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["evidence_tier"] = "E1"
        self.assert_invalid(data, "requires evidence tier >=E2")

    def test_no_status_with_positive_tier_fails(self):
        data = shipped()
        capability(data, "bare_metal_control")["evidence_tier"] = "E3"
        self.assert_invalid(data, "must carry tier E0")

    def test_reproduced_with_weak_tier_fails(self):
        data = shipped()
        combination(data, "slim-14.40-elnino-entry-kernel-payloads")[
            "evidence_tier"] = "E1"
        self.assert_invalid(data, "'reproduced' requires")

    def test_theoretical_with_strong_tier_fails(self):
        data = shipped()
        combination(data, "slim-14.40-linux-boot")["evidence_tier"] = "E2"
        self.assert_invalid(data, "'theoretical' may carry at most")

    def test_missing_source_refs_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["source_refs"] = []
        self.assert_invalid(data, "source_refs must be a non-empty list")

    def test_dangling_source_ref_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["source_refs"] = \
            ["no-such-source"]
        self.assert_invalid(data, "does not match any source id")

    def test_source_without_url_or_path_fails(self):
        data = shipped()
        data["sources"].append({
            "id": "empty-source", "title": "Nothing",
            "kind": "primary", "accessed": "2026-12-26"})
        self.assert_invalid(data, "must carry an https url or a path")

    def test_duplicate_capability_id_fails(self):
        data = shipped()
        data["capabilities"].append(
            copy.deepcopy(capability(data, "kernel_data_read_write")))
        self.assert_invalid(data, "duplicate capability id")

    def test_missing_required_capability_fails(self):
        data = shipped()
        data["capabilities"] = [
            c for c in data["capabilities"] if c["id"] != "linux_boot"]
        self.assert_invalid(data, "required row 'linux_boot' is missing")

    def test_missing_slim_1440_reproduced_entry_fails(self):
        data = shipped()
        for combo in data["combinations"]:
            if combo["hardware"] == "PS5 Slim" \
                    and combo["firmware"] == "14.40" \
                    and combo["classification"] == "reproduced":
                combo["classification"] = "theoretical"
                combo["evidence_tier"] = "E1"
        self.assert_invalid(
            data, "missing the reproduced PS5 Slim 14.40 entry")

    def test_wildcard_firmware_fails(self):
        data = shipped()
        combination(data, "slim-14.42-elnino-entry")["firmware"] = "14.xx"
        self.assert_invalid(data, "exact 'NN.NN' string")

    def test_capability_scope_widened_fails(self):
        data = shipped()
        capability(data, "kernel_data_read_write")["scope"]["firmware"] = \
            "14.42"
        self.assert_invalid(data, "scope must be exactly")

    def test_wrong_target_fails(self):
        data = shipped()
        data["target"]["firmware"] = "13.60"
        self.assert_invalid(data, "target.firmware")

    def test_wrong_schema_version_fails(self):
        data = shipped()
        data["schema_version"] = 2
        self.assert_invalid(data, "schema_version")

    def test_non_boolean_claim_fails(self):
        data = shipped()
        data["linux_boot"] = "false"
        self.assert_invalid(data, "linux_boot: must be a boolean")

    def test_top_level_and_capability_disagreement_fails(self):
        data = shipped()
        cap = capability(data, "hypervisor_escape")
        cap["status"] = "not-claimed"  # still false; flip boolean instead
        data["hv_escape"] = True
        self.assert_invalid(data, "disagrees with capability")

    def test_missing_project_doc_path_fails_with_repo_root(self):
        data = shipped()
        for source in data["sources"]:
            if source["id"] == "project-trigger-watch":
                source["path"] = "docs/NO-SUCH-DOC.md"
        errors = validate_baseline.validate_baseline(
            data, repo_root=REPO_ROOT)
        self.assertTrue(any("does not exist in the repo" in e
                            for e in errors), errors)


class CliTests(unittest.TestCase):
    def test_cli_rejects_mutated_matrix(self):
        data = shipped()
        data["linux_boot"] = True
        data["hv_escape"] = True
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "matrix.json"
            path.write_text(json.dumps(data), encoding="utf-8")
            proc = run_cli(str(path))
        self.assertEqual(proc.returncode, 1)
        self.assertIn("INVALID", proc.stdout)
        self.assertIn("trigger", proc.stdout)

    def test_cli_rejects_malformed_json(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / "matrix.json"
            path.write_text("{not json", encoding="utf-8")
            proc = run_cli("--json", str(path))
        self.assertEqual(proc.returncode, 1)
        self.assertFalse(json.loads(proc.stdout)["valid"])

    def test_cli_rejects_missing_file(self):
        proc = run_cli(str(TOOL_DIR / "no-such-matrix.json"))
        self.assertEqual(proc.returncode, 1)
        self.assertIn("INVALID", proc.stdout)


if __name__ == "__main__":
    unittest.main()
