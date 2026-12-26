#!/usr/bin/env python3
"""Offline tests for upstream_check.py. No network is used.

Run from anywhere:
    python3 -m unittest discover -s tools/upstream-check/tests -v
or:
    python3 tools/upstream-check/tests/test_upstream_check.py
"""

import importlib.util
import json
import subprocess
import sys
import unittest
from pathlib import Path

HERE = Path(__file__).resolve().parent
TOOL_DIR = HERE.parent
FIXTURES = HERE / "fixtures"
SCRIPT = TOOL_DIR / "upstream_check.py"

spec = importlib.util.spec_from_file_location("upstream_check", SCRIPT)
upstream_check = importlib.util.module_from_spec(spec)
spec.loader.exec_module(upstream_check)


def fixture(name):
    return (FIXTURES / name).read_text(encoding="utf-8")


def run_cli(*args):
    return subprocess.run(
        [sys.executable, str(SCRIPT)] + list(args),
        capture_output=True, text=True, timeout=60)


class ParseTests(unittest.TestCase):
    def test_baseline_fixture_matches_baseline_json(self):
        baseline = upstream_check.load_baseline(TOOL_DIR / "baseline.json")
        supported, signals = upstream_check.parse_supported(
            fixture("readme-baseline.md"))
        self.assertEqual(signals, [])
        self.assertEqual(supported["phat_slim"],
                         baseline["loader"]["supported"]["phat_slim"])
        self.assertEqual(supported["pro"],
                         baseline["loader"]["supported"]["pro"])
        self.assertEqual(supported["unspecified"], [])
        self.assertEqual(max(supported["phat_slim"],
                             key=upstream_check.version_key), "13.60")

    def test_faq_no_is_not_a_trigger(self):
        # The baseline README contains ">=14.00" in its FAQ; that must
        # parse as the documented "No", never as supported firmware.
        text = fixture("readme-baseline.md")
        self.assertEqual(upstream_check.parse_faq_ge_14_00(text), "no")
        supported, _ = upstream_check.parse_supported(text)
        all_versions = [v for vs in supported.values() for v in vs]
        self.assertNotIn("14.00", all_versions)
        self.assertNotIn("14.40", all_versions)

    def test_trigger_fixture(self):
        text = fixture("readme-trigger.md")
        supported, _ = upstream_check.parse_supported(text)
        self.assertIn("14.40", supported["phat_slim"])
        self.assertEqual(upstream_check.parse_faq_ge_14_00(text), "changed")

    def test_wildcard_and_ge_signals(self):
        text = ("## PS5 firmware\n\n**PS5 Phat and Slim:**\n"
                "- **13.60**, **14.xx** with M.2 support\n")
        _, signals = upstream_check.parse_supported(text)
        self.assertEqual(len(signals), 1)

    def test_negated_line_ignored(self):
        text = ("## PS5 firmware\n\n**PS5 Phat and Slim:**\n"
                "- **13.60** with M.2 support\n"
                "- **14.40** is not supported\n")
        supported, signals = upstream_check.parse_supported(text)
        self.assertEqual(supported["phat_slim"], ["13.60"])
        self.assertEqual(signals, [])

    def test_error_fixture_raises(self):
        with self.assertRaises(upstream_check.CheckError):
            upstream_check.parse_supported(fixture("readme-error.md"))

    def test_empty_text_raises(self):
        with self.assertRaises(upstream_check.CheckError):
            upstream_check.parse_supported("")

    def test_patches_baseline_has_no_signal(self):
        self.assertEqual(
            upstream_check.patches_signals(fixture("patches-baseline.md")),
            [])

    def test_patches_14xx_mention_is_a_signal(self):
        hits = upstream_check.patches_signals(
            "Rest mode works on system software 3.00 to 14.40.\n")
        self.assertEqual(len(hits), 1)
        self.assertEqual(upstream_check.patches_signals(
            "Firmware 14.40 is not supported.\n"), [])


class CliTests(unittest.TestCase):
    def test_baseline_exit_0_no_diff(self):
        proc = run_cli("--from-file", str(FIXTURES / "readme-baseline.md"),
                       "--patches-from-file",
                       str(FIXTURES / "patches-baseline.md"))
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        self.assertIn("diff vs baseline: none", proc.stdout)
        self.assertIn("no trigger", proc.stdout)

    def test_trigger_exit_2(self):
        proc = run_cli("--from-file", str(FIXTURES / "readme-trigger.md"),
                       "--no-patches")
        self.assertEqual(proc.returncode, 2, proc.stdout + proc.stderr)
        self.assertIn("TRIGGER SIGNAL", proc.stdout)
        self.assertIn("14.40", proc.stdout)

    def test_error_exit_1(self):
        proc = run_cli("--from-file", str(FIXTURES / "readme-error.md"),
                       "--no-patches")
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)
        self.assertIn("ERROR", proc.stderr)

    def test_missing_file_exit_1(self):
        proc = run_cli("--from-file", str(FIXTURES / "does-not-exist.md"),
                       "--no-patches")
        self.assertEqual(proc.returncode, 1, proc.stdout + proc.stderr)

    def test_quiet_baseline_prints_nothing(self):
        proc = run_cli("--from-file", str(FIXTURES / "readme-baseline.md"),
                       "--no-patches", "--quiet")
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        self.assertEqual(proc.stdout, "")

    def test_json_output(self):
        proc = run_cli("--from-file", str(FIXTURES / "readme-baseline.md"),
                       "--no-patches", "--json")
        self.assertEqual(proc.returncode, 0, proc.stdout + proc.stderr)
        result = json.loads(proc.stdout)
        self.assertEqual(result["result"], "no-trigger")
        self.assertEqual(result["max_supported"], "13.60")
        self.assertEqual(result["faq_ge_14_00"], "no")


if __name__ == "__main__":
    unittest.main()

class SeverityTests(unittest.TestCase):
    def test_pro_only_1440_is_watch_not_trigger(self):
        base = {"loader": {"supported": {"phat_slim": ["13.60"], "pro": ["13.60"]},
                           "faq_ge_14_00": "no"}}
        trig, watch, _ = upstream_check.compare(
            base, {"phat_slim": ["13.60"], "pro": ["13.60", "14.40"]},
            [], "no", [])
        self.assertEqual(trig, [])
        self.assertTrue(watch)

    def test_acknowledged_suppresses_repeat(self):
        base = {"loader": {"supported": {"phat_slim": ["13.60"]},
                           "faq_ge_14_00": "no"},
                "acknowledged": {"supported": ["14.40"],
                                 "patches_hits": ["14.40 note"]}}
        trig, watch, _ = upstream_check.compare(
            base, {"phat_slim": ["13.60", "14.40"]}, [], "no",
            ["14.40 note"])
        self.assertEqual((trig, watch), ([], []))
