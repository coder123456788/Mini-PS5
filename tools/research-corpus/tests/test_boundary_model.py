"""Property tests for boundary_model: exhaustive BFS reachability.

The core property is checked over *every* evidence subset
(2**9 = 512 scenarios), BFS-exploring every reachable configuration
in each: no configuration may violate an invariant, attained history
may only grow, and linux/hv may only appear when their evidence
tokens are present. This is a model of evidence prerequisites, not
vulnerability discovery; hypothetical tokens are placeholders.
"""
import itertools
import json
import sys
import unittest
from dataclasses import replace
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from boundary_model import (  # noqa: E402
    ALL_EVIDENCE, CURRENT_EVIDENCE_14_40, EVIDENCE_INFO, INVARIANTS,
    MISSING_EVIDENCE, MODEL_LABEL, STATES, TRANSITIONS, Configuration,
    Evidence, State, enabled_transitions, initial_configuration,
    invariant_violations, reachable_configurations, reachable_states,
    shortest_path, step, successors, summary, validate_model,
)

MATRIX = (Path(__file__).resolve().parents[2]
          / "baseline" / "privilege-matrix.json")


def all_evidence_subsets():
    tokens = sorted(ALL_EVIDENCE, key=lambda e: e.value)
    for r in range(len(tokens) + 1):
        for combo in itertools.combinations(tokens, r):
            yield frozenset(combo)


class TestExhaustiveReachability(unittest.TestCase):
    def test_every_evidence_subset_every_configuration_invariants(self):
        scenarios = 0
        configurations = 0
        for evidence in all_evidence_subsets():
            scenarios += 1
            for config in reachable_configurations(evidence):
                configurations += 1
                self.assertEqual(
                    invariant_violations(config), (),
                    f"{config} violates invariants")
                self.assertEqual(config.evidence, evidence)
                # Headline invariants, restated directly:
                if State.LINUX in config.attained:
                    self.assertTrue(
                        {State.HV, State.KERNEL_TEXT, State.BARE_METAL}
                        <= config.attained)
                    self.assertIn(Evidence.BARE_METAL_HANDOFF, evidence)
                if State.HV in config.attained:
                    self.assertIn(Evidence.HV_CROSSING, evidence)
                # Successors: attained only grows, state is attained,
                # and every successor is itself invariant-clean.
                for transition, nxt in successors(config):
                    self.assertTrue(config.attained <= nxt.attained)
                    self.assertEqual(
                        nxt.attained, config.attained | {transition.target})
                    self.assertEqual(invariant_violations(nxt), ())
        self.assertEqual(scenarios, 2 ** len(ALL_EVIDENCE))
        self.assertGreater(configurations, scenarios)

    def test_linux_reachable_iff_all_minimum_evidence_present(self):
        # Linux needs the full minimum chain; the hardware-attack
        # token is the only token that is neither necessary nor
        # (with the rest) harmful.
        required = {
            Evidence.KERNEL_DATA_RW, Evidence.HV_CROSSING,
            Evidence.KERNEL_TEXT_CONTROL, Evidence.BARE_METAL_HANDOFF,
            Evidence.LOADER_INTEGRATION, Evidence.PLATFORM_VALIDATION,
        }
        for evidence in all_evidence_subsets():
            self.assertEqual(
                State.LINUX in reachable_states(evidence),
                required <= evidence,
                f"linux reachability wrong for {sorted(evidence)}")

    def test_hv_reachable_iff_kernel_data_and_hv_crossing(self):
        for evidence in all_evidence_subsets():
            self.assertEqual(
                State.HV in reachable_states(evidence),
                {Evidence.KERNEL_DATA_RW, Evidence.HV_CROSSING} <= evidence,
                f"hv reachability wrong for {sorted(evidence)}")

    def test_no_hv_from_kernel_data_or_payload_alone(self):
        # The current-evidence ceiling, and each provided token alone
        # and in every provided-only combination.
        provided = sorted(CURRENT_EVIDENCE_14_40, key=lambda e: e.value)
        for r in range(len(provided) + 1):
            for combo in itertools.combinations(provided, r):
                reached = reachable_states(frozenset(combo))
                self.assertTrue(
                    reached <= {State.USERLAND, State.KERNEL_DATA,
                                State.PAYLOAD})
                self.assertNotIn(State.HV, reached)
                self.assertNotIn(State.LINUX, reached)


class TestCurrentEvidence(unittest.TestCase):
    def test_current_reachable_exactly_userland_kernel_data_payload(self):
        self.assertEqual(
            reachable_states(CURRENT_EVIDENCE_14_40),
            {State.USERLAND, State.KERNEL_DATA, State.PAYLOAD})
        for state in (State.KERNEL_TEXT, State.HV, State.BARE_METAL,
                      State.LINUX):
            self.assertIsNone(shortest_path(CURRENT_EVIDENCE_14_40, state))

    def test_no_evidence_only_userland(self):
        self.assertEqual(reachable_states(frozenset()), {State.USERLAND})
        self.assertEqual(shortest_path(frozenset(), State.USERLAND), ())

    def test_kernel_data_alone_no_payload_no_hv(self):
        reached = reachable_states({Evidence.KERNEL_DATA_RW})
        self.assertEqual(reached, {State.USERLAND, State.KERNEL_DATA})

    def test_summary_current(self):
        s = summary()
        self.assertEqual(s["reachable_states"],
                         ["userland", "kernel-data", "payload"])
        self.assertEqual(s["unreachable_states"],
                         ["kernel-text", "hv", "bare-metal", "linux"])
        self.assertFalse(s["linux_reachable"])
        self.assertIsNone(s["shortest_path_to_linux"])
        self.assertIn("not vulnerability discovery", s["label"])
        json.dumps(s)  # serialisable


class TestHypotheticalEvidence(unittest.TestCase):
    def test_all_evidence_reaches_every_state(self):
        self.assertEqual(reachable_states(ALL_EVIDENCE), set(STATES))

    def test_shortest_linux_path_order(self):
        self.assertEqual(
            shortest_path(ALL_EVIDENCE, State.LINUX),
            ("userland_to_kernel_data", "kernel_data_to_hv",
             "hv_to_kernel_text", "kernel_text_to_bare_metal",
             "bare_metal_to_linux"))

    def test_every_path_to_linux_crosses_in_order(self):
        # Enumerate all simple paths (no repeated configuration)
        # under full evidence; each linux path must attain hv, then
        # kernel-text, then bare-metal, then linux, in that order.
        paths = []

        def dfs(config, trail, seen):
            if config.state is State.LINUX:
                paths.append(trail)
                return
            for transition, nxt in successors(config):
                if nxt not in seen:
                    dfs(nxt, trail + (transition,), seen | {nxt})

        start = initial_configuration(ALL_EVIDENCE)
        dfs(start, (), {start})
        self.assertGreaterEqual(len(paths), 1)
        for trail in paths:
            targets = [t.target for t in trail]
            order = [targets.index(s) for s in
                     (State.HV, State.KERNEL_TEXT, State.BARE_METAL,
                      State.LINUX)]
            self.assertEqual(order, sorted(order), trail)
            self.assertEqual(trail[-1].id, "bare_metal_to_linux")

    def test_removing_each_minimum_token_breaks_linux(self):
        cases = [
            (Evidence.HV_CROSSING, State.HV),
            (Evidence.BARE_METAL_HANDOFF, State.BARE_METAL),
            (Evidence.LOADER_INTEGRATION, State.LINUX),
            (Evidence.PLATFORM_VALIDATION, State.LINUX),
        ]
        for token, blocked in cases:
            reached = reachable_states(ALL_EVIDENCE - {token})
            self.assertNotIn(State.LINUX, reached, token)
            self.assertNotIn(blocked, reached, token)
        # Kernel-text has two abstract evidence routes; removing both
        # blocks text, bare-metal and linux but not hv.
        reached = reachable_states(ALL_EVIDENCE - {
            Evidence.KERNEL_TEXT_CONTROL, Evidence.HARDWARE_ATTACK_XOM})
        self.assertIn(State.HV, reached)
        for state in (State.KERNEL_TEXT, State.BARE_METAL, State.LINUX):
            self.assertNotIn(state, reached)

    def test_hardware_text_alone_cannot_reach_bare_metal_or_linux(self):
        evidence = CURRENT_EVIDENCE_14_40 | {
            Evidence.HARDWARE_ATTACK_XOM, Evidence.BARE_METAL_HANDOFF,
            Evidence.LOADER_INTEGRATION, Evidence.PLATFORM_VALIDATION}
        reached = reachable_states(evidence)
        self.assertIn(State.KERNEL_TEXT, reached)
        self.assertNotIn(State.HV, reached)
        self.assertNotIn(State.BARE_METAL, reached)
        self.assertNotIn(State.LINUX, reached)


class TestModelStructure(unittest.TestCase):
    def test_validate_model_clean(self):
        self.assertEqual(validate_model(), [])

    def test_states_exact(self):
        self.assertEqual(
            [s.value for s in STATES],
            ["userland", "kernel-data", "payload", "kernel-text",
             "hv", "bare-metal", "linux"])

    def test_label_says_not_vuln_discovery(self):
        self.assertIn("not vulnerability discovery", MODEL_LABEL)
        self.assertTrue(INVARIANTS)

    def test_weakened_edges_rejected_by_validate_model(self):
        by_id = {t.id: t for t in TRANSITIONS}
        weak_hv = replace(by_id["kernel_data_to_hv"],
                          required_evidence=frozenset())
        errors = validate_model(
            tuple(weak_hv if t.id == weak_hv.id else t
                  for t in TRANSITIONS))
        self.assertTrue(any("hv" in e for e in errors), errors)

        weak_linux = replace(by_id["bare_metal_to_linux"],
                             required_attained=frozenset())
        errors = validate_model(
            tuple(weak_linux if t.id == weak_linux.id else t
                  for t in TRANSITIONS))
        self.assertTrue(any("linux" in e for e in errors), errors)

        fake_provided = replace(by_id["kernel_data_to_hv"],
                                status="provided")
        errors = validate_model(
            tuple(fake_provided if t.id == fake_provided.id else t
                  for t in TRANSITIONS))
        self.assertTrue(errors)

    def test_step_and_enabled(self):
        config = initial_configuration()
        self.assertEqual([t.id for t in enabled_transitions(config)],
                         ["userland_to_kernel_data"])
        config = step(config, "userland_to_kernel_data")
        self.assertEqual(config.state, State.KERNEL_DATA)
        with self.assertRaises(ValueError):
            step(config, "kernel_data_to_hv")  # no HV evidence currently
        with self.assertRaises(ValueError):
            step(config, "no_such_transition")
        config = step(config, "kernel_data_to_payload")
        config = step(config, "payload_to_userland")
        self.assertEqual(config.state, State.USERLAND)
        self.assertIn(State.PAYLOAD, config.attained)  # history kept

    def test_unknown_evidence_rejected(self):
        with self.assertRaises(ValueError):
            initial_configuration({"hv_escape_please"})

    def test_invariant_checker_catches_fabricated_configs(self):
        fabricated_linux = Configuration(
            State.LINUX, frozenset({State.USERLAND, State.LINUX}),
            CURRENT_EVIDENCE_14_40)
        self.assertIn("no-linux-without-hv-text-handoff",
                      invariant_violations(fabricated_linux))
        fabricated_hv = Configuration(
            State.HV,
            frozenset({State.USERLAND, State.KERNEL_DATA, State.HV}),
            CURRENT_EVIDENCE_14_40)
        self.assertIn("no-hv-from-kernel-data-alone",
                      invariant_violations(fabricated_hv))


class TestMatrixConsistency(unittest.TestCase):
    """Model must not drift from tools/baseline/privilege-matrix.json."""

    @classmethod
    def setUpClass(cls):
        cls.matrix = json.loads(MATRIX.read_text())

    def test_current_and_missing_match_matrix(self):
        caps = {c["id"]: c for c in self.matrix["capabilities"]}
        for token, info in EVIDENCE_INFO.items():
            cap = caps[info.capability_ref]
            if token in CURRENT_EVIDENCE_14_40:
                self.assertEqual(info.status, "provided-current")
                self.assertEqual(cap["status"], "available", token)
                self.assertEqual(info.evidence_tier, cap["evidence_tier"])
            else:
                self.assertIn(token, MISSING_EVIDENCE)
                self.assertEqual(info.status, "missing-hypothetical")
                self.assertEqual(cap["status"], "no", token)
                self.assertEqual(info.evidence_tier, "E0")
        self.assertFalse(self.matrix["hv_escape"])
        self.assertFalse(self.matrix["linux_boot"])

    def test_minimum_capability_order_matches_matrix(self):
        matrix_order = [m["id"] for m in sorted(
            self.matrix["minimum_linux_capabilities"],
            key=lambda m: m["order"])]
        self.assertTrue(all(
            m["status"] == "missing"
            for m in self.matrix["minimum_linux_capabilities"]))
        model_order = [
            EVIDENCE_INFO[token].minimum_capability_id
            for token in (Evidence.HV_CROSSING,
                          Evidence.KERNEL_TEXT_CONTROL,
                          Evidence.BARE_METAL_HANDOFF,
                          Evidence.LOADER_INTEGRATION,
                          Evidence.PLATFORM_VALIDATION)]
        self.assertEqual(model_order, matrix_order)


if __name__ == "__main__":
    unittest.main()
