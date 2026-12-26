import copy, json, sys, unittest
from pathlib import Path
HERE = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(HERE))
from validate_baseline import validate_baseline, load_baseline
from boundary_report import render

DATA = load_baseline(HERE / "privilege-matrix.json")

class Boundary(unittest.TestCase):
    def test_matrix_valid(self):
        self.assertEqual(validate_baseline(DATA), [])
    def test_provided_vs_protected(self):
        v = {o["id"]: o["verdict"] for o in DATA["boundary_operations"]}
        self.assertEqual(v["read_kernel_data"], "provided")
        self.assertEqual(v["execute_unsigned_elf_payload"], "provided")
        self.assertEqual(v["write_kernel_text"], "protected")
        self.assertEqual(v["access_hypervisor_memory_vmcb"], "protected")
        self.assertEqual(v["bare_metal_linux_handoff"], "protected")
    def test_flipping_protected_to_provided_rejected(self):
        d = copy.deepcopy(DATA)
        for o in d["boundary_operations"]:
            if o["id"] == "write_kernel_text":
                o["verdict"] = "provided"; o["evidence_tier"] = "E2"
        self.assertTrue(validate_baseline(d))
    def test_missing_required_op_rejected(self):
        d = copy.deepcopy(DATA)
        d["boundary_operations"] = [o for o in d["boundary_operations"]
                                    if o["id"] != "bare_metal_linux_handoff"]
        self.assertTrue(validate_baseline(d))
    def test_documented_unverified_tier_cap(self):
        d = copy.deepcopy(DATA)
        for o in d["boundary_operations"]:
            if o["verdict"] == "documented-unverified":
                o["evidence_tier"] = "E3"
        self.assertTrue(validate_baseline(d))
    def test_render_states_verdict(self):
        r = render(DATA)
        self.assertIn("linux_boot=False", r)
        self.assertIn("Minimum capabilities", r)
    def test_minimum_order(self):
        self.assertEqual([m["order"] for m in DATA["minimum_linux_capabilities"]],
                         [1, 2, 3, 4, 5])

if __name__ == "__main__":
    unittest.main()
