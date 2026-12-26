# Mini PS5 — Development Roadmap

Goal: a realistic, technically grounded path toward booting Linux on a
PlayStation 5 Slim on firmware **14.40**. Firmware is never updated.
Development happens off-console (Windows/Linux PC, Mini PS4 for Linux
testing). Nothing in this roadmap claims hardware compatibility or a
working exploit without evidence.

## Verified vs hypothesis

### Verified (primary sources, checked 2026-12-26)

- Public `ps5-linux-loader` supports selected Phat/Slim firmwares
  3.00–13.60 (Pro 11.00–13.60); 14.00+ is explicitly unsupported and
  downgrade is impossible. See `docs/BOOT-CHAIN.md`.
- No publicly verified hypervisor escape exists for 14.40; a homebrew
  entry point alone does not boot Linux.
- PS5 Slim hardware (Oberon APU, 8c/16t Zen 2, RDNA 2 36 CU, 16 GB
  GDDR6 unified) and Linux driver status on supported firmwares are
  documented in `docs/HARDWARE.md`. The blocker on 14.40 is firmware
  access, not drivers.
- The C11 framework in `homebrew/starter/` builds and passes unit
  tests off-console, and in GitHub Actions CI.

### Hypothesis / unknown

- Whether a hypervisor escape for 14.40 will ever be published.
- Whether the loader will add 14.40 Slim support if one appears.
- Exact usable RAM, GPU clock behaviour and driver quirks on a Slim
  under Linux at 14.40 — unmeasurable until Linux boots there.
- Any timeline. There is none; milestones below are gated on evidence.

## Milestones

### M0 — Research baseline (done)

- [x] Hardware compatibility document (`docs/HARDWARE.md`)
- [x] Boot-chain document (`docs/BOOT-CHAIN.md`)
- [x] Portable C11 framework with CI (`homebrew/starter/`)
- [x] Platform abstraction, firmware version handling, hardware-info
      reporting (documented spec, labelled not-measured)

### M1 — Off-console development readiness

Testable on PC and Mini PS4; no console involvement.

- [ ] Reproduce framework build/test on Mini PS4 (Arch, gcc/make)
- [ ] Reproduce framework build/test on Windows (MinGW)
- [ ] Host hardware-info backend for Linux (`/proc`, `/sys`) and
      Windows, clearly separated from documented PS5 specifications
- [ ] Structured logging to file with rotation, for future boot logs
- [ ] Config file loading from disk (path supplied by platform layer)

### M2 — Linux bring-up knowledge (supported-firmware literature)

Research only; no 14.40 assumptions.

- [ ] Document kernel config and driver set used by ps5-linux on
      supported firmwares (amdgpu, storage, network, audio)
- [ ] Document rootfs/boot-media layout (USB FAT32 boot partition,
      optional M.2 rootfs) from primary sources
- [ ] Build a generic x86_64 Linux test image/rootfs on PC and boot it
      in a VM; validate the userspace we would want on PS5
- [ ] Rehearse the same userspace on Mini PS4 (real console-class
      AMD APU Linux, already working)

### M3 — 14.40 watch and readiness

- [ ] Track primary sources for: loader adding 14.40, or a credible
      hypervisor-escape release explicitly covering 14.40 Slim
- [ ] Keep firmware preserved at 14.40; automatic updates off
- [ ] Pre-stage (do not purchase yet) USB/M.2 requirements list from
      `docs/BOOT-CHAIN.md`; buy only when a trigger fires

### M4 — First boot attempt (only if M3 trigger fires)

Gated: requires primary-source 14.40 support. Not scheduled.

- [ ] Verify support claim against the loader repository itself
- [ ] Prepare boot media per upstream instructions
- [ ] First boot: capture logs, hardware report, driver status
- [ ] Compare measured hardware info against documented spec;
      update `docs/HARDWARE.md` with measured values, labelled as such

### M5 — Mini PS5 userspace

- [ ] Port framework platform layer to the booted Linux environment
- [ ] Desktop/session setup comparable to Mini PS4
- [ ] Performance and stability notes, one variable at a time

## Rules

- Verify compatibility from primary sources; never assume support.
- Separate confirmed facts, experimental results and speculation.
- Test off-console first; preserve firmware 14.40; no firmware update.
- Original code only; no exploit steps in this repository.
- A milestone is done only with evidence: test output, CI run, or a
  cited primary source.
