import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from corpus_index import index_paths, index_text, tier_for  # noqa: E402

FIX = Path(__file__).parent / "fixtures"


class TestCorpusIndex(unittest.TestCase):
    def test_extracts_fw_capability_tier(self):
        d = index_text("x.md", "Verified kernel data R/W on 14.40 Slim.\n"
                               "Hypervisor escape patched in 14.10.\n"
                               "Linux boot theoretical on 14.40.\n")
        self.assertEqual(len(d["claims"]), 3)
        self.assertTrue(d["claims"][0]["mentions_14_40"])
        self.assertEqual(d["claims"][0]["tier"], "verified")
        self.assertEqual(d["claims"][1]["tier"], "patched")
        self.assertEqual(d["claims"][2]["tier"], "theoretical")

    def test_unknown_tier_default_no_upgrade(self):
        self.assertEqual(tier_for("hypervisor escape exists"), "unknown")

    def test_urls_and_hash(self):
        d = index_text("x.md", "see https://example.com/a and kernel text")
        self.assertEqual(d["urls"], ["https://example.com/a"])
        self.assertEqual(len(d["sha256"]), 64)

    def test_no_capability_no_claim(self):
        self.assertEqual(index_text("x.md", "firmware 14.40 only")["claims"], [])

    def test_fixture_dir_summary(self):
        r = index_paths([FIX])
        self.assertGreaterEqual(r["documents"], 1)
        self.assertGreater(r["claims"], 0)
        self.assertIn("hypervisor_escape", r["by_capability"])


if __name__ == "__main__":
    unittest.main()
