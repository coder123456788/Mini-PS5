# Mini PS5 development roadmap (build-first)

Direction set 2026-12-27: build original technology, not only audits
of other people's work. Ultimate objective unchanged: own PS5 Slim
14.40 jailbreak path, then Linux boot. Firmware stays 14.40.
Parked research avenues stay parked without new evidence. No exploit
is claimed without proof; nothing unverified is deployed on retail
hardware. Original code is kept separate from external components
(pinned, licensed, hash-recorded in the integration manifest).

## Lanes, in priority order

1. **Homebrew framework** (`homebrew/starter/`, `homebrew/payload/`):
   portable C11 modules, host-tested, then payload-target builds with
   the pinned SDK. Arena + diagnostics landed cycle 2, payload-side use cycle 3;
   next: hardware/diagnostics reporting depth.
2. **Payload infrastructure**: ELF handling (validator landed:
   `src/elfcheck.*` + `elf_check` CLI), deterministic builds,
   cross-machine CI reproduction of recorded hashes.
3. **Hardware/diagnostics**: hwinfo/hwcompat host-measured vs
   documented-spec separation; payload-side read-only reporting.
4. **Offline analysis tools**: baseline/evidence validators,
   disclosure watch, corpus tools — regression-tested, evidence-tiered.
5. **Kernel-to-hypervisor boundary research**: only genuinely new
   questions/hypotheses; parked avenues (root-0 resume, hypercall
   validation, DMA/PSP, exception delivery, APIC/#SX, AIO) reopen
   only on new primary evidence.
6. **Linux-boot readiness**: boot-media checker, loader trigger watch,
   readiness gates R1–R9. Loader support ends at 13.60 today;
   hypervisor access on 14.40 is the missing stage.

## Cycle rule

Every development cycle ships code + tests + docs + a commit.
Documentation alone does not count as a cycle.

## Landed this cycle

- `elfcheck` ELF64 validator: header/machine/type, program-header
  bounds, PT_LOAD file bounds, alignment congruence, overlap,
  entry-in-exec-segment, W+X and build-id warnings (reproducibility
  signal). Pure in-memory, overflow-checked, unit-tested with
  synthetic ELFs, CLI `elf_check <file>` (exit 0/1/2).
  Validating structure does not prove a payload runs on console.

- Cycle 2: `src/arena.*` caller-owned bump allocator (alignment,
  overflow-checked zero-alloc, strdup, mark/rewind, stats, no
  malloc/OS calls) and `src/diag.*` fixed diagnostics ring log
  (sequence/level/code/value/message, dropped count, formatter,
  no allocation or I/O). Host tests `test_arena_diag`; 8 suites pass.
  Off-console framework code; not console-verified.

- Cycle 3: cross-machine kstuff reproducibility root-caused and
  fixed — upstream `$(shell find ...)` link order inherited
  filesystem readdir order; sorting SRC reproduces recorded
  `e455ad24…c0a` in two clean local builds (different paths,
  cmp-identical), regression `test_build_inputs.sh`. Deviation 5
  (sorted BearSSL archive members, `cdb96d7`) then went green on
  Actions (run 52115538374): cross-machine reproducibility proven.
  Payload
  arena/diag integration shipped, host tests pass, payload ELF
  hash `e3616624…de54` twice identical. Console-verified
  2026-12-28 via the Payload Manager custom repository
  (`payload-repo/`) on retail Slim 14.40.
