import sys
import tempfile
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from audit_claims import audit_paths  # noqa: E402


def audit_text(text, name="doc.md"):
    with tempfile.TemporaryDirectory() as td:
        p = Path(td) / name
        p.write_text(text)
        return audit_paths([p])


def kinds(result):
    return [f["kind"] for f in result["finding_list"]]


class TestAuditClaims(unittest.TestCase):
    def test_negated_verified_flagged(self):
        r = audit_text(
            "No publicly verified hypervisor escape exists for 14.40.\n"
            "Source: https://example.com/a\n")
        self.assertIn("negated_verified", kinds(r))

    def test_clean_verified_claim_not_flagged_as_negated(self):
        r = audit_text(
            "Verified kernel data R/W on 14.40 Slim, retail tested [1].\n"
            "1. https://example.com/a\n")
        self.assertNotIn("negated_verified", kinds(r))
        self.assertNotIn("unsupported_compat", kinds(r))

    def test_polarity_conflict_same_capability_firmware(self):
        r = audit_text(
            "Hypervisor escape verified working on 14.40 [1].\n"
            "Hypervisor escape patched, unsupported on 14.40 [2].\n"
            "https://example.com/a https://example.com/b\n")
        conflicts = [f for f in r["finding_list"]
                     if f["kind"] == "polarity_conflict"]
        self.assertEqual(len(conflicts), 1)
        self.assertEqual(conflicts[0]["firmwares"], ["14.40"])

    def test_no_polarity_conflict_across_firmwares(self):
        r = audit_text(
            "Hypervisor escape verified working on 13.60 [1].\n"
            "Hypervisor escape patched, unsupported on 14.40 [2].\n"
            "https://example.com/a https://example.com/b\n")
        self.assertNotIn("polarity_conflict", kinds(r))

    def test_unsupported_compat_hedged_range(self):
        r = audit_text(
            "Payload execution supported 14.00-14.42, heading range, "
            "14.40 untested.\nhttps://example.com/a\n")
        self.assertIn("unsupported_compat", kinds(r))
        self.assertIn("range_widening", kinds(r))

    def test_unsupported_compat_no_test_no_citation(self):
        r = audit_text("Linux loader support includes 14.40 Slim.\n"
                       "https://example.com/a\n")
        self.assertIn("unsupported_compat", kinds(r))

    def test_mixed_tier_line(self):
        r = audit_text(
            "Verified working on 13.60; seems patched on 14.10, "
            "hypervisor escape [1].\nhttps://example.com/a\n")
        self.assertIn("mixed_tier_line", kinds(r))

    def test_heading_and_requirement_counted(self):
        r = audit_text("# Linux boot on 14.40\n"
                       "Hypervisor escape missing, blocker for 14.40.\n"
                       "https://example.com/a\n")
        self.assertEqual(kinds(r).count("heading_or_requirement"), 2)

    def test_doc_without_sources(self):
        r = audit_text("Kernel data R/W payload execution on 14.40.\n")
        self.assertIn("doc_without_sources", kinds(r))

    def test_stale_corpus_count(self):
        r = audit_text(
            "First run: 221 claims, 36 mention 14.40, "
            "172 tier-unknown.\n"
            "Verified payload execution on 14.40 [1].\n"
            "https://example.com/a\n")
        stale = [f for f in r["finding_list"]
                 if f["kind"] == "stale_corpus_count"]
        self.assertEqual(len(stale), 3)

    def test_tier_definition_conflict(self):
        with tempfile.TemporaryDirectory() as td:
            a = Path(td) / "a.md"
            b = Path(td) / "b.md"
            a.write_text("E3 independent replication. Payload [1].\n"
                         "https://example.com/a\n")
            b.write_text("E3 integrated release meeting support. "
                         "Payload [1].\nhttps://example.com/b\n")
            r = audit_paths([a, b])
        self.assertIn("tier_definition_conflict", kinds(r))

    def test_confidence_without_basis(self):
        r = audit_text(
            "Confidence high (~90%+) no hypervisor escape on 14.40.\n"
            "https://example.com/a\n")
        self.assertIn("confidence_no_basis", kinds(r))

    def test_verified_no_firmware(self):
        r = audit_text("Verified hypervisor escape demonstrated [1].\n"
                       "https://example.com/a\n")
        self.assertIn("verified_no_firmware", kinds(r))


if __name__ == "__main__":
    unittest.main()
