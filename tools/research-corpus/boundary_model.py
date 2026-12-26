#!/usr/bin/env python3
"""Abstract privilege-boundary state machine for PS5 Slim 14.40.

LABEL: this is an evidence-prerequisite model, NOT vulnerability
discovery. It contains no exploit, PoC, payload, or console code, and
it proposes no technique for crossing any boundary. Hypothetical
evidence tokens below are placeholders for *future primary evidence*
that does not currently exist in the checked sources; naming a token
is not a claim that the corresponding capability is attainable, and
absence of a public route is not proof that none exists.

Purpose (ORIGINAL-RESEARCH-PLAN.md task 3): make the boundary claims
in docs/ps5/KERNEL-BOUNDARY-14.40.md and
tools/baseline/privilege-matrix.json mechanically checkable. Given a
set of evidence tokens, exhaustive BFS over configurations answers
"which boundary states are reachable, and what evidence would a
transition require?" -- so a future claim can be slotted in as a
token and its consequences (and non-consequences) read off exactly,
instead of argued by analogy. In particular, under current 14.40
evidence the reachable states are exactly userland, kernel-data and
payload; hv, kernel-text, bare-metal and linux are unreachable.

Model shape
-----------
A configuration is ``(state, attained, evidence)``:

- ``state``    -- current boundary position (one of STATES).
- ``attained`` -- every state visited so far in this scenario. It
  only grows; returning from payload to userland does not erase the
  fact that kernel-data was attained. Guards on the bare-metal and
  linux transitions inspect ``attained``, which is what makes
  "no linux without hv + kernel-text + handoff" an invariant of
  every reachable configuration rather than a property of one path.
- ``evidence`` -- the scenario's evidence tokens, fixed for a run.
  A transition fires only if all its required tokens are present.

Ordering hv -> kernel-text -> bare-metal -> linux follows
``minimum_linux_capabilities`` in the privilege matrix (HV crossing,
kernel .text control / XOM defeat, bare-metal handoff, loader
integration, retail validation). The one alternative edge,
kernel-data -> kernel-text via a hypothetical hardware attack,
reflects the documented "HV compromise or hardware attack" wording
for kernel XOM; it deliberately still cannot reach bare-metal or
linux, because those guards require hv in ``attained``.

Pure Python, standard library only, no I/O in the model itself
(the ``__main__`` block only prints a JSON summary).
"""
import json
from collections import deque
from dataclasses import dataclass
from enum import Enum

MODEL_LABEL = (
    "Abstract boundary/evidence model only -- not vulnerability "
    "discovery, not an exploit or PoC, no console code. Hypothetical "
    "evidence tokens are placeholders for future primary evidence "
    "that does not currently exist in checked sources."
)
TARGET = {"hardware": "PS5 Slim", "firmware": "14.40"}


class State(str, Enum):
    USERLAND = "userland"
    KERNEL_DATA = "kernel-data"
    PAYLOAD = "payload"
    KERNEL_TEXT = "kernel-text"
    HV = "hv"
    BARE_METAL = "bare-metal"
    LINUX = "linux"


STATES = tuple(State)


class Evidence(str, Enum):
    # Provided under current checked evidence (E2, retail Slim 14.40).
    KERNEL_DATA_RW = "kernel_data_read_write_exact_slim_14_40"
    CREDENTIAL_PATCHING = "credential_security_flag_patching_exact_slim_14_40"
    PAYLOAD_EXECUTION = "unsigned_elf_payload_execution_exact_slim_14_40"
    # Missing (E0): placeholders for future primary evidence only.
    HV_CROSSING = "hypervisor_crossing_exact_slim_14_40"
    KERNEL_TEXT_CONTROL = "kernel_text_control_xom_defeat_exact_slim_14_40"
    HARDWARE_ATTACK_XOM = "hardware_attack_kernel_xom_defeat"
    BARE_METAL_HANDOFF = "bare_metal_handoff_resume_path_exact_slim_14_40"
    LOADER_INTEGRATION = "linux_loader_integration_14_40_slim"
    PLATFORM_VALIDATION = "retail_slim_platform_validation"


@dataclass(frozen=True)
class EvidenceInfo:
    token: Evidence
    status: str  # "provided-current" | "missing-hypothetical"
    evidence_tier: str  # matrix tier: E2 provided, E0 missing
    capability_ref: str  # id in privilege-matrix.json capabilities
    minimum_capability_id: str | None  # id in minimum_linux_capabilities
    notes: str


EVIDENCE_INFO = {
    info.token: info
    for info in (
        EvidenceInfo(
            Evidence.KERNEL_DATA_RW, "provided-current", "E2",
            "kernel_data_read_write", None,
            "Data-plane R/W only; not kernel-text control, not HV access.",
        ),
        EvidenceInfo(
            Evidence.CREDENTIAL_PATCHING, "provided-current", "E2",
            "credential_security_flag_patching", None,
            "uid/gid 0 and security-flag patching verified by porter.",
        ),
        EvidenceInfo(
            Evidence.PAYLOAD_EXECUTION, "provided-current", "E2",
            "unsigned_elf_payload_execution", None,
            "Unsigned ELF in GameOS userland; not ring-0, not bare metal.",
        ),
        EvidenceInfo(
            Evidence.HV_CROSSING, "missing-hypothetical", "E0",
            "hypervisor_escape", "hv_crossing",
            "No public 14.40 route; known HV bug class is <=13.60, "
            "patched before 14.40. Placeholder, not a technique.",
        ),
        EvidenceInfo(
            Evidence.KERNEL_TEXT_CONTROL, "missing-hypothetical", "E0",
            "kernel_text_plaintext_read_write", "kernel_text_control",
            "Kernel XOM still enforced; data R/W does not cross it.",
        ),
        EvidenceInfo(
            Evidence.HARDWARE_ATTACK_XOM, "missing-hypothetical", "E0",
            "kernel_text_plaintext_read_write", None,
            "Documented alternative wording for disabling kernel XOM "
            "(HV compromise or hardware attack). Abstract placeholder; "
            "alone it still cannot reach bare-metal/linux in this model.",
        ),
        EvidenceInfo(
            Evidence.BARE_METAL_HANDOFF, "missing-hypothetical", "E0",
            "bare_metal_control", "bare_metal_handoff",
            "Bare-metal CPU/memory handoff (resume path); requires HV "
            "crossing first in the matrix dependency order.",
        ),
        EvidenceInfo(
            Evidence.LOADER_INTEGRATION, "missing-hypothetical", "E0",
            "ps5_linux_loader_support", "loader_port_14_40",
            "Loader support stops at 13.60; >=14.00 answered No.",
        ),
        EvidenceInfo(
            Evidence.PLATFORM_VALIDATION, "missing-hypothetical", "E0",
            "linux_boot", "platform_validation",
            "Retail Slim hardware/driver validation; upstream support "
            "alone would not be readiness.",
        ),
    )
}

# Evidence actually present for Slim 14.40 in checked sources.
CURRENT_EVIDENCE_14_40 = frozenset(
    token for token, info in EVIDENCE_INFO.items()
    if info.status == "provided-current"
)
MISSING_EVIDENCE = frozenset(
    token for token, info in EVIDENCE_INFO.items()
    if info.status == "missing-hypothetical"
)
ALL_EVIDENCE = frozenset(Evidence)


@dataclass(frozen=True)
class Transition:
    id: str
    source: State
    target: State
    required_evidence: frozenset
    required_attained: frozenset = frozenset()
    status: str = "protected-missing"  # provided | protected-missing | de-escalation
    enforcing_layer: str = ""
    notes: str = ""
    source_refs: tuple = ()


TRANSITIONS = (
    Transition(
        id="userland_to_kernel_data",
        source=State.USERLAND, target=State.KERNEL_DATA,
        required_evidence=frozenset({Evidence.KERNEL_DATA_RW}),
        status="provided", enforcing_layer="none-data-plane",
        notes="Entry chain yields kernel data R/W (E2). Data plane only.",
        source_refs=("elnino-14.40-porter-report",
                     "project-feasibility-14.40"),
    ),
    Transition(
        id="kernel_data_to_payload",
        source=State.KERNEL_DATA, target=State.PAYLOAD,
        required_evidence=frozenset(
            {Evidence.CREDENTIAL_PATCHING, Evidence.PAYLOAD_EXECUTION}),
        required_attained=frozenset({State.KERNEL_DATA}),
        status="provided", enforcing_layer="none-userland",
        notes="Payload is a userland process with elevated credentials, "
              "not ring-0 and not an escalation past kernel-data.",
        source_refs=("elnino-repo", "ps5-payload-sdk", "ps5-payload-elfldr"),
    ),
    Transition(
        id="payload_to_userland",
        source=State.PAYLOAD, target=State.USERLAND,
        required_evidence=frozenset(),
        status="de-escalation", enforcing_layer="none-userland",
        notes="Payload process exit. Attained history is retained; "
              "this edge grants nothing.",
        source_refs=("project-kernel-boundary",),
    ),
    Transition(
        id="kernel_data_to_hv",
        source=State.KERNEL_DATA, target=State.HV,
        required_evidence=frozenset({Evidence.HV_CROSSING}),
        required_attained=frozenset({State.KERNEL_DATA}),
        status="protected-missing", enforcing_layer="hypervisor",
        notes="Decisive kernel->HV boundary. Kernel-data evidence alone "
              "never enables this edge: a separate HV-crossing token, "
              "absent under current evidence, is required. While the "
              "HV is intact the documented ceiling is data-only attacks.",
        source_refs=("psdevwiki-hypervisor", "specter-hardwear-2023",
                     "ps5-linux-loader", "byepervisor-reborn"),
    ),
    Transition(
        id="hv_to_kernel_text",
        source=State.HV, target=State.KERNEL_TEXT,
        required_evidence=frozenset({Evidence.KERNEL_TEXT_CONTROL}),
        required_attained=frozenset({State.HV}),
        status="protected-missing", enforcing_layer="kernel-xom",
        notes="Kernel .text plaintext/control (XOM defeat), listed "
              "after HV crossing in the matrix dependency order.",
        source_refs=("psdevwiki-xom", "psdevwiki-hypervisor"),
    ),
    Transition(
        id="kernel_data_to_kernel_text_hardware",
        source=State.KERNEL_DATA, target=State.KERNEL_TEXT,
        required_evidence=frozenset({Evidence.HARDWARE_ATTACK_XOM}),
        required_attained=frozenset({State.KERNEL_DATA}),
        status="protected-missing", enforcing_layer="kernel-xom",
        notes="Abstract placeholder for the documented 'HV compromise "
              "or hardware attack' wording. Even with this token, "
              "bare-metal/linux guards still require hv attained.",
        source_refs=("psdevwiki-xom",),
    ),
    Transition(
        id="kernel_text_to_bare_metal",
        source=State.KERNEL_TEXT, target=State.BARE_METAL,
        required_evidence=frozenset({Evidence.BARE_METAL_HANDOFF}),
        required_attained=frozenset({State.HV, State.KERNEL_TEXT}),
        status="protected-missing", enforcing_layer="hypervisor",
        notes="Bare-metal CPU/memory handoff; guard requires both hv "
              "and kernel-text already attained, plus handoff evidence.",
        source_refs=("ps5-linux-loader", "project-kernel-boundary"),
    ),
    Transition(
        id="bare_metal_to_linux",
        source=State.BARE_METAL, target=State.LINUX,
        required_evidence=frozenset(
            {Evidence.LOADER_INTEGRATION, Evidence.PLATFORM_VALIDATION}),
        required_attained=frozenset(
            {State.HV, State.KERNEL_TEXT, State.BARE_METAL}),
        status="protected-missing", enforcing_layer="hypervisor",
        notes="Linux boot additionally requires loader integration for "
              "14.40 Slim and retail platform validation.",
        source_refs=("ps5-linux-loader", "project-kernel-boundary"),
    ),
)

TRANSITIONS_BY_ID = {t.id: t for t in TRANSITIONS}

# Invariants, as (id, statement). invariant_violations() enforces them.
INVARIANTS = (
    ("no-linux-without-hv-text-handoff",
     "linux attained => hv, kernel-text and bare-metal attained, and "
     "bare-metal handoff evidence present"),
    ("no-hv-from-kernel-data-alone",
     "hv attained => hypervisor-crossing evidence present; kernel-data "
     "(and payload) evidence alone never suffices"),
    ("no-bare-metal-without-hv-and-text",
     "bare-metal attained => hv and kernel-text attained, and handoff "
     "evidence present"),
    ("no-kernel-text-without-text-evidence",
     "kernel-text attained => kernel-text-control or hardware-attack "
     "evidence present"),
    ("no-linux-without-loader-and-validation",
     "linux attained => loader-integration and platform-validation "
     "evidence present"),
    ("payload-requires-kernel-data",
     "payload attained => kernel-data attained (payload is userland, "
     "not a shortcut past the kernel-data boundary)"),
    ("current-state-attained",
     "the current state is always in attained"),
)


@dataclass(frozen=True)
class Configuration:
    state: State
    attained: frozenset
    evidence: frozenset


def _checked_evidence(evidence):
    evidence = frozenset(evidence)
    unknown = evidence - ALL_EVIDENCE
    if unknown:
        raise ValueError(
            f"unknown evidence token(s): {sorted(str(u) for u in unknown)}")
    return evidence


def initial_configuration(evidence=CURRENT_EVIDENCE_14_40):
    return Configuration(State.USERLAND, frozenset({State.USERLAND}),
                         _checked_evidence(evidence))


def enabled_transitions(config, transitions=TRANSITIONS):
    return tuple(
        t for t in transitions
        if t.source is config.state
        and t.required_evidence <= config.evidence
        and t.required_attained <= config.attained
    )


def step(config, transition_id, transitions=TRANSITIONS):
    """Apply one transition by id; raise ValueError if not enabled."""
    for t in enabled_transitions(config, transitions):
        if t.id == transition_id:
            return Configuration(t.target, config.attained | {t.target},
                                 config.evidence)
    raise ValueError(
        f"transition {transition_id!r} not enabled from "
        f"{config.state.value} with evidence "
        f"{sorted(e.value for e in config.evidence)}")


def successors(config, transitions=TRANSITIONS):
    return tuple(
        (t, Configuration(t.target, config.attained | {t.target},
                          config.evidence))
        for t in enabled_transitions(config, transitions)
    )


def reachable_configurations(evidence=CURRENT_EVIDENCE_14_40,
                             transitions=TRANSITIONS):
    """Exhaustive BFS over configurations for one evidence scenario."""
    start = initial_configuration(evidence)
    seen = {start}
    queue = deque([start])
    while queue:
        config = queue.popleft()
        for _, nxt in successors(config, transitions):
            if nxt not in seen:
                seen.add(nxt)
                queue.append(nxt)
    return frozenset(seen)


def reachable_states(evidence=CURRENT_EVIDENCE_14_40,
                     transitions=TRANSITIONS):
    return frozenset(
        c.state for c in reachable_configurations(evidence, transitions))


def shortest_path(evidence, target, transitions=TRANSITIONS):
    """Shortest transition-id path to ``target``, or None if unreachable."""
    start = initial_configuration(evidence)
    if target is State.USERLAND:
        return ()
    parent = {start: None}  # config -> (previous config, transition id)
    queue = deque([start])
    while queue:
        config = queue.popleft()
        for t, nxt in successors(config, transitions):
            if nxt in parent:
                continue
            parent[nxt] = (config, t.id)
            if nxt.state is target:
                path = []
                node = nxt
                while parent[node] is not None:
                    prev, tid = parent[node]
                    path.append(tid)
                    node = prev
                return tuple(reversed(path))
            queue.append(nxt)
    return None


def invariant_violations(config):
    """Return the ids of INVARIANTS violated by one configuration."""
    attained, evidence = config.attained, config.evidence
    bad = []
    if State.LINUX in attained and not (
            {State.HV, State.KERNEL_TEXT, State.BARE_METAL} <= attained
            and Evidence.BARE_METAL_HANDOFF in evidence):
        bad.append("no-linux-without-hv-text-handoff")
    if State.HV in attained and Evidence.HV_CROSSING not in evidence:
        bad.append("no-hv-from-kernel-data-alone")
    if State.BARE_METAL in attained and not (
            {State.HV, State.KERNEL_TEXT} <= attained
            and Evidence.BARE_METAL_HANDOFF in evidence):
        bad.append("no-bare-metal-without-hv-and-text")
    if State.KERNEL_TEXT in attained and not (
            {Evidence.KERNEL_TEXT_CONTROL, Evidence.HARDWARE_ATTACK_XOM}
            & evidence):
        bad.append("no-kernel-text-without-text-evidence")
    if State.LINUX in attained and not (
            {Evidence.LOADER_INTEGRATION, Evidence.PLATFORM_VALIDATION}
            <= evidence):
        bad.append("no-linux-without-loader-and-validation")
    if State.PAYLOAD in attained and State.KERNEL_DATA not in attained:
        bad.append("payload-requires-kernel-data")
    if config.state not in attained:
        bad.append("current-state-attained")
    return tuple(bad)


def validate_model(transitions=TRANSITIONS):
    """Structural checks on the transition table; [] means well-formed.

    Catches edits that would silently weaken the boundary: an edge
    into hv without the HV-crossing token, into bare-metal/linux
    without the attained-history guards, duplicate ids, self-loops,
    or a 'provided' edge that depends on missing evidence.
    """
    errors = []
    ids = [t.id for t in transitions]
    if len(ids) != len(set(ids)):
        errors.append("duplicate transition ids")
    for t in transitions:
        if t.source is t.target:
            errors.append(f"{t.id}: self-loop")
        if not t.required_evidence <= ALL_EVIDENCE:
            errors.append(f"{t.id}: unknown required evidence")
        if t.target is State.HV and \
                Evidence.HV_CROSSING not in t.required_evidence:
            errors.append(f"{t.id}: edge into hv without HV-crossing "
                          "evidence")
        if t.target is State.BARE_METAL and not (
                {State.HV, State.KERNEL_TEXT} <= t.required_attained
                and Evidence.BARE_METAL_HANDOFF in t.required_evidence):
            errors.append(f"{t.id}: edge into bare-metal without "
                          "hv+kernel-text attained and handoff evidence")
        if t.target is State.LINUX and not (
                t.source is State.BARE_METAL
                and {State.HV, State.KERNEL_TEXT, State.BARE_METAL}
                <= t.required_attained
                and {Evidence.LOADER_INTEGRATION,
                     Evidence.PLATFORM_VALIDATION}
                <= t.required_evidence):
            errors.append(f"{t.id}: edge into linux without bare-metal "
                          "source, hv+kernel-text+bare-metal attained, "
                          "and loader+validation evidence")
        if t.status == "provided" and \
                not t.required_evidence <= CURRENT_EVIDENCE_14_40:
            errors.append(f"{t.id}: marked provided but requires "
                          "evidence missing under current 14.40 evidence")
        if t.status == "protected-missing" and \
                t.required_evidence <= CURRENT_EVIDENCE_14_40:
            errors.append(f"{t.id}: marked protected-missing but enabled "
                          "by current 14.40 evidence alone")
    if CURRENT_EVIDENCE_14_40 & MISSING_EVIDENCE:
        errors.append("evidence token both current and missing")
    if CURRENT_EVIDENCE_14_40 | MISSING_EVIDENCE != ALL_EVIDENCE:
        errors.append("evidence tokens not partitioned current/missing")
    return errors


def summary(evidence=CURRENT_EVIDENCE_14_40):
    """JSON-serialisable reachability summary for one scenario."""
    evidence = _checked_evidence(evidence)
    reached = reachable_states(evidence)
    return {
        "label": MODEL_LABEL,
        "target": TARGET,
        "evidence_present": sorted(e.value for e in evidence),
        "evidence_missing": sorted(
            e.value for e in ALL_EVIDENCE - evidence),
        "reachable_states": [s.value for s in STATES if s in reached],
        "unreachable_states": [s.value for s in STATES if s not in reached],
        "linux_reachable": State.LINUX in reached,
        "shortest_path_to_linux": (
            list(shortest_path(evidence, State.LINUX))
            if State.LINUX in reached else None),
    }


def main():
    print(json.dumps({
        "current_evidence_14_40": summary(CURRENT_EVIDENCE_14_40),
        "hypothetical_all_evidence": summary(ALL_EVIDENCE),
    }, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
