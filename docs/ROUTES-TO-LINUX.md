# Routes to Linux Execution — What Each One Actually Proves

Status as of 26 December 2026. Target console: retail PlayStation 5
Slim, firmware **14.40**, preserved — never updated for this project.

This document compares the publicly documented routes that are
sometimes conflated with "Linux on PS5": the community loader on
supported firmwares, official development/test hardware, other-OS /
virtualisation / homebrew environments, and PS4 Linux as a testing
analogue. It is a map of what each route proves and does not prove
for the target console. It contains no exploitation, jailbreak, DNS
or payload-deployment instructions, and no procedure for any route.

It does not repeat the boot architecture
([`BOOT-CHAIN.md`](BOOT-CHAIN.md)), the trigger criteria
([`TRIGGER-WATCH.md`](TRIGGER-WATCH.md)), or the prerequisite
breakdown ([`ps5/PREREQUISITES.md`](ps5/PREREQUISITES.md)). Read
those for *why* 14.40 is blocked; read this for *which other things
exist* and why none of them is a substitute.

Labels: **Verified** (stated in a primary source checked for this
document), **Experimental** (marked work-in-progress or unstable by
its own source), **Speculation** (plausible but not established in a
primary source; recorded so it is not mistaken for fact).

## Summary

| Route | Linux kernel on retail Slim 14.40? | Status |
|---|---|---|
| `ps5-linux-loader` on listed firmwares ≤ 13.60 | No — 14.40 is not listed; ≥ 14.00 explicitly unsupported | Verified, for other firmwares |
| `pLinux5-NG` (alternative high-firmware loader) | No — own README says only 13.20; development stopped, repo archived | Experimental |
| Official devkit / testkit (PlayStation Partners) | No — authorised game-development hardware; no public Linux route, and not retail hardware | Verified as a programme; Linux use not documented |
| Official "Other OS" on PS5 | No such feature found in public Sony documentation | Verified absence of evidence (see §3.1) |
| Hypervisor as a general VM host / nested virtualisation | No — documented as virtualisation-based security for GameOS only | Verified (design description, version caveat) |
| PS4 backward compatibility on PS5 | No — runs signed PS4 titles, not arbitrary code or an OS | Verified |
| Homebrew payload SDK (code inside GameOS) | No — payloads run in the guest OS; the hypervisor boundary remains | Verified |
| BC-250 board (cut-down PS5 APU, PC form) | Not a console at all — Linux on similar silicon | Verified, as an analogue only |
| PS4 Linux (Mini PS4) | Not a PS5 — rehearsal/test platform only | Verified, as an analogue only |

**Verdict (Verified):** no publicly documented route today boots a
Linux kernel on a retail PS5 Slim on firmware 14.40. Every route
below is either for different firmware, different hardware, a
different privilege level, or a different machine.

## 1. Community loader on supported firmwares (≤ 13.60)

### 1.1 `ps5-linux-loader` — the main route

**Verified.** The project describes itself as a Linux payload
implementing hypervisor exploits to run a custom bootloader, using
patched hypervisor vulnerabilities. At commit
`14276a7bdbd735c3b87dcd80a7deabbf351aa0b3` (checked 2026-12-26) its
README lists selected firmwares per model — Phat/Slim in the
3.00–7.61, 11.00–11.60, 12.00–12.70 and 13.00–13.60 groups, Pro in
the 11.00–13.60 groups, with gaps (for example nothing between 7.61
and 11.00) and M.2 support absent on 3.xx. The headline "3.00-13.60"
is a span, not blanket coverage: only the enumerated versions are
supported. The FAQ answers support for firmware ≥ 14.00 with "No",
states downgrading is impossible, and describes the result as a
soft-mod that must be re-run per boot, with no dual-boot and no
standby/resume for Linux, and the internal SSD unmodified. [1]

The companion PS5 Linux Wiki documents the resulting hardware
support per model (CPU/GPU, HDMI, Ethernet, Wi-Fi, Bluetooth, USB,
M.2, Blu-ray), with per-unit variation (HDMI encoder, wireless chip,
southbridge revision) deciding some rows, and marks several
features experimental (40-CU unlock, 4K120, USB-C DisplayPort, warm
reboots, suspend-to-idle outside one distribution). [2] Driver-level
detail for this project is in [`HARDWARE.md`](HARDWARE.md) and
[`KERNEL-DRIVERS.md`](KERNEL-DRIVERS.md).

**What it proves.** Bare-metal Linux on retail PS5 hardware is
achievable *where an applicable hypervisor vulnerability exists and
the loader supports that exact firmware and model*: the kernel,
drivers, image and userspace side of the problem are substantially
solved for those firmwares.

**What it does not prove for Slim 14.40.** Anything about 14.40
bootability. Support is per-firmware, the known hypervisor
vulnerability is reported patched at 14.00 or 14.10 (exact firmware
unresolved; see [`ps5/PREREQUISITES.md`](ps5/PREREQUISITES.md)), and
the project states ≥ 14.00 will not be supported. A Slim booting
Linux on 13.60 is evidence about 13.60, not about 14.40, and
version-number proximity is not evidence either
([`TRIGGER-WATCH.md`](TRIGGER-WATCH.md), false-positive rules).

**Prerequisites (on a supported firmware).** A console already on
an exactly listed firmware (no downgrade exists to get there from
14.40), a separate firmware-appropriate entry chain — the loader
does not include one — and the boot media/peripherals documented in
[`BOOT-MEDIA.md`](BOOT-MEDIA.md). None of these is actionable on the
target console; in particular, no media purchase is justified while
14.40 is unsupported.

**Risks (documented).** Soft-mod fragility: the process repeats per
boot, Linux standby is unsupported, some monitors black-screen or
lose HDMI audio at some modes, and a "wasn't turned off properly"
repair screen after Linux is described by the project as normal.
The larger project risk is firmware drift: updating a supported
console past its listed version is irreversible, which is the
mirror image of why this project preserves 14.40 rather than
chasing a hypothetical future window. [1][2]

### 1.2 `pLinux5-NG` — alternative loader, experimental and stopped

**Experimental.** A separate project (created 2026-10-13) set out
to port the loader's boot path to a different high-firmware
hypervisor escape, targeting 8.xx–13.60 in its title. Its own
README, however, says it is "VERY Work-in-progress, currently only
13.20 is supported", that development has stopped, that a further
uncommitted branch could boot Linux without GPU support but
sometimes left the console needing a factory reset, and the
repository is archived (checked 2026-12-26 at commit
`9085a2fb02fa5a5bc87d6f0e244201129de40f6b`). [3] Its description of
the main loader's range (3.00–7.61) is also stale relative to the
main loader's current list in §1.1, a reminder to date every claim.

**What it proves.** That more than one hypervisor-escape-based
loader approach has existed for high firmwares, and that headline
firmware ranges in a project title can run far ahead of its tested
support.

**What it does not prove for Slim 14.40.** Anything: its tested
claim stops at 13.20, it is unmaintained, and its author's own
stability warning (factory-reset recovery) puts it below this
project's evidence bar even for its claimed firmware.

**Prerequisites / risks.** Same class as §1.1, plus abandonment
risk and the documented brick-and-reset failure mode. Recorded
here so that secondary reporting about it is not mistaken for a
second, independent path to 14.40. Under the trigger watch, a
fork or alternative project only counts with explicit 14.40 Slim
coverage, shipped integration and retail-hardware evidence.

## 2. Official development and test hardware

**Verified.** Sony Interactive Entertainment publicly offers
complimentary PS5 development hardware to newly registered
PlayStation Partners: once a partner is registered and its game
concept accepted, it may request one development kit and one test
kit, on loan, returnable within two years or earlier at SIE's
request, under SIE's standard terms (SIE blog, published
2022-07-26, updated 2026-10-05, checked 2026-12-26). [4]
Community hardware records list testkit model numbers distinct
from retail (for example DFI-T1000AA, and DFI-T7000AA for Pro), and
secondary reporting describes devkit/testkit units with debug
settings, activation/licence requirements, and expired units that
cannot be used for their intended purpose. [5][6]

**What it proves.** An authorised route exists to run *signed
development builds of games* on PS5-class hardware, with official
tools and documentation, for registered developers with an
accepted concept. That is a real, legitimate route — to game
development.

**What it does not prove for Slim 14.40.**

- It is not a Linux route. No public Sony documentation found for
  this document offers installing Linux (or any third-party OS) on
  a devkit/testkit, let alone on retail hardware. What the kits
  may do under NDA-covered documentation is **Speculation** and is
  not a basis for project decisions.
- It is not retail evidence. The loader project's own support
  definition treats devkit results as not proving retail behaviour
  (see [`ps5/PREREQUISITES.md`](ps5/PREREQUISITES.md)), and this
  project's testing matrix is retail-only for the same reason.
- It does not convert the target console. A loaned kit is separate,
  returnable hardware under contract; it says nothing about what
  the retail Slim on 14.40 can boot.

**Prerequisites.** Partner registration, an accepted game concept,
agreement to SIE's terms, and return of the hardware. Eligibility,
current terms and regional availability are confirmed inside the
partner programme, not in public documentation, so the 2022 offer
should be re-verified there before being relied on.

**Risks.** Contractual (loan, return, use restrictions), practical
(activation expiry on units outside the programme, per secondary
reporting [6]), and evidential: time spent on kit hardware
produces no transferable claim about retail 14.40. Buying a stray
devkit/testkit outside the programme is not an official route and
is not recommended here; title, activation and legality are all
uncertain.

## 3. Other-OS, virtualisation and homebrew environments

### 3.1 Official "Other OS" — a PS3 feature with no PS5 equivalent found

**Verified (historical).** Early PS3 models had an official
"Install Other OS" feature; Sony removed it in PS3 firmware 3.21
(2010), citing security concerns, and the slimmer PS3 had already
shipped without it. [7]

**Verified (absence of evidence).** No public Sony documentation
found for this document announces an equivalent feature for PS5.
That is a statement about the public record checked, not proof of
what Sony might do in future; a future official feature would be
recognised the same way as any trigger event — in a primary Sony
source, naming the retail model and firmware.

**What it proves / does not prove.** It proves Sony has shipped an
official alternate-OS route before and withdrew it; it provides
zero evidence that one exists or is planned for PS5, and the PS3
precedent if anything shows such a feature can be removed by
firmware update — another reason this project never updates the
target console on speculation.

### 3.2 The PS5 hypervisor is not a general VM host

**Verified, with the version caveat in
[`BOOT-CHAIN.md`](BOOT-CHAIN.md).** Public documentation describes
the PS5 hypervisor as a small virtual machine monitor used
primarily for virtualisation-based security: it virtualises the
kernel and user mode (GameOS) only, does not run multiple VMs,
and does not use nested virtualisation. Its hypercall surface is a
handful of calls, several of them IOMMU configuration. [8]

**Consequence.** There is no documented "run Linux as a guest
alongside GameOS" route: the hypervisor offers no general guest
interface for a second OS, and early reporting that higher
firmwares might run Linux "inside a virtual environment" was
superseded by the native support list in §1.1 — it should not be
revived as a 14.40 hope without a primary source. Running a
hypervisor *inside* Linux (for example KVM) is a question that
only arises after Linux boots, so it is downstream of the blocker,
not a way around it; no claim about its status on PS5 Linux is
made here.

### 3.3 PS4 backward compatibility is not an OS route

**Verified.** Sony documents PS4 backward compatibility as playing
PS4 games (disc or digital, model-dependent) on PS5, with Game
Boost for select titles. [9] It is a signed-title compatibility
feature. It does not expose a general-purpose environment, does
not run arbitrary code, and does not boot another operating
system; a PS4 *Linux* image is not a PS4 game and gains nothing
from this feature. (The hypervisor documentation's note that
CPUID exits are handled "presumably for PS4 emulation" is the
wiki's own hedge and is kept as such. [8])

### 3.4 Homebrew payloads inside GameOS — Linux-like, not Linux

**Verified.** A public payload SDK exists for developing payloads
targeted at exploited PS5s, with FreeBSD-derived headers among its
components (checked 2026-12-26 at commit
`dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0`). [10] Code built this
way runs inside the GameOS guest, under the hypervisor. That is a
genuine development environment — POSIX-flavoured, ELF-based, on
the real hardware — and this project's homebrew starter work is
the off-console counterpart of that idea.

**What it does not prove.** It does not cross the hypervisor
boundary, so it cannot boot a Linux kernel, load Linux drivers,
or take bare-metal control of page tables, devices and interrupts
([`BOOT-CHAIN.md`](BOOT-CHAIN.md) §2). A homebrew entry point on
14.40 therefore changes the homebrew picture without changing the
Linux verdict at all — the exact false positive
[`TRIGGER-WATCH.md`](TRIGGER-WATCH.md) warns against. No
deployment procedure is documented here.

**Prerequisites / risks.** By the SDK's own description it targets
already-exploited consoles, so it presupposes an entry chain this
document does not describe; stability and persistence limits of
that environment are entry-chain properties, not SDK properties,
and are out of scope here.

### 3.5 BC-250: Linux on PS5-class silicon, without a console

**Verified (community documentation).** The AMD BC-250 is a
mining board built around a cut-down PS5 APU ("Oberon" / "Cyan
Skillfish": fewer active CPU cores and GPU compute units than a
PS5, 16 GB GDDR6, DisplayPort output, conventional PC-style board
firmware and storage). Community documentation covers running
Linux distributions on it, with board-specific limitations (for
example no hardware video encode/decode, IOMMU problems requiring
it to be disabled, cooling and power requirements). [11] The
loader project's own tips note that BC-250 configurations and
tools partly apply to PS5 Linux, which is the documented overlap.
[1]

**What it proves.** The APU family's CPU/GPU/memory complex is
well exercised under Linux with open drivers — useful background
for kernel, Mesa and userspace expectations.

**What it does not prove for Slim 14.40.** Anything about the
console boot chain: the BC-250 has no PS5 secure boot, no GameOS,
no hypervisor barrier, and different board I/O (no PS5 southbridge,
HDMI encoder variants, wireless chips or internal SSD arrangement).
It is an analogue for silicon, not for the console. It is recorded
for completeness; this project makes no purchase recommendation.

## 4. PS4 Linux as the testing-platform analogue

**Verified.** PS4 Linux is a mature, separate ecosystem: a
firmware-agnostic kexec-style loader whose public mirror (checked
2026-12-26 at commit `5e843ec88908521661eecebd5e814b081eae3021`)
lists supported PS4 firmwares including 13.50, across the Aeolia,
Belize and Baikal southbridges. [12] This project's own Mini PS4 —
a PS4 Slim on firmware 13.50 running an Arch-based Linux desktop —
is boot-proven and recorded in [`ps4/SETUP.md`](ps4/SETUP.md), and
serves as the physical test host described in
[`ps4/TESTING.md`](ps4/TESTING.md) and
[`USERSPACE-REHEARSAL.md`](USERSPACE-REHEARSAL.md).

**What it proves.** Userspace readiness: package set, desktop
configuration, portable-code behaviour, build/test routine and
evidence habits can all be rehearsed today on console-class AMD
hardware we control, so that a future PS5 trigger would meet a
prepared userspace rather than a blank page.

**What it does not prove for Slim 14.40.** Bootability, in any
respect. The PS4 has a different security architecture and no
equivalent hypervisor barrier in this path; its firmware numbers
are unrelated to PS5 firmware numbers (PS4 13.50 and PS5 13.60 are
not neighbouring versions of anything); its southbridge, GPU and
driver set differ. Findings, firmware verdicts and boot methods do
not transfer between the PS4 and PS5 tracks
([`ps5/README.md`](ps5/README.md)). Host-measured PS4 figures must
never be presented as PS5 measurements.

**Prerequisites / risks.** Already satisfied for Mini PS4 as
recorded; the standing risks are the recorded ones — preserve the
known-good boot configuration, keep the fallback image, change one
variable at a time, and never update either console's firmware.
No PS4 exploitation or deployment procedure is documented here.

## 5. Upstream support is not our readiness

**Explicit rule.** Even if an upstream project adds 14.40 Slim
support tomorrow, that alone does **not** mean this project is
ready to boot Linux, and it does not by itself authorise an
attempt. Upstream adding support ≠ we are ready. Readiness
additionally requires, in order:

1. The trigger criteria verified in primary sources on the day
   ([`TRIGGER-WATCH.md`](TRIGGER-WATCH.md)): explicit 14.40 Slim
   coverage, a hypervisor-escape basis, shipped loader integration
   with README/FAQ updated to match, retail-hardware evidence, and
   no update/downgrade requirement.
2. The prerequisite rows re-checked against the new evidence
   ([`ps5/PREREQUISITES.md`](ps5/PREREQUISITES.md)) — including the
   rows that are hypotheses today (resume handoff, memory map,
   drivers on this exact firmware and per-unit variants).
3. Our own verification matrix
   ([`ps5/TESTING-MATRIX.md`](ps5/TESTING-MATRIX.md)) run as
   written: safety gates first, pre-written claim scope, per-unit
   variants recorded, evidence attached to every pass, and Fail /
   Blocked rows published alongside passes. Until then every row
   stays `Not run (gated)`.

A result on another firmware, model, devkit, board or console
never fills a matrix row for retail Slim 14.40. Conversely, a
completed matrix for the variants actually tested is what would
let this project claim readiness — scoped to exactly those
variants, no wider.

## Uncertainties kept open

- The exact firmware (14.00 or 14.10) that closed the known
  hypervisor vulnerability, and the unreconciled PSDevWiki table
  cells around it — see
  [`ps5/PREREQUISITES.md`](ps5/PREREQUISITES.md). Nothing in this
  document depends on resolving it.
- Whether devkit/testkit capabilities under NDA documentation go
  beyond game development. Public sources do not say, and this
  project does not speculate its way to a route.
- Whether any future Sony feature, upstream loader change or new
  hypervisor research will cover 14.40. The trigger watch exists
  precisely because this is unknown; preserving 14.40 keeps the
  option open without betting on it.
- Secondary reporting about all routes above (news, videos,
  forums) was used only as leads. Where it conflicted with a
  primary source — for example stale firmware ranges — the primary
  source was followed and the conflict noted.

## Sources

Checked 26 December 2026. Primary sources unless marked secondary.

1. ps5-linux-loader README and FAQ (commit
   `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`) —
   <https://github.com/ps5-linux/ps5-linux-loader>
2. PS5 Linux Wiki, Hardware status —
   <https://wiki.ps5-linux.eu/getting-started/hardware/>
3. pLinux5-NG README (commit
   `9085a2fb02fa5a5bc87d6f0e244201129de40f6b`, archived) —
   <https://github.com/pLabs5/pLinux5-NG>
4. Sony Interactive Entertainment, "Complimentary PlayStation
   Development Hardware" (published 2022-07-26, updated
   2026-10-05) —
   <https://www.sie.com/en/blog/playstation-indies-development-hardware-loan-program/>
5. PS5 Developer Wiki, Serial Database (testkit model numbers) —
   <https://www.psdevwiki.com/ps5/Serial_Database>
6. Secondary reporting on devkit/testkit debug settings and
   activation (Wololo, 2021-08-15; Notebookcheck, 2022-09-27) —
   <https://wololo.net/2021/08/15/ps5-devkit-testkit-debug-settings-pictures-surface/>
   and
   <https://www.notebookcheck.net/Sony-PlayStation-5-developer-kit-with-display-and-2-5-TB-SSD-highlighted-in-new-video.657992.0.html>
7. PlayStation.Blog, "PS3 Firmware (v3.21) Update" (2010-03-28) —
   <https://blog.playstation.com/2010/03/28/ps3-firmware-v3-21-update>
8. PS5 Developer Wiki, Hypervisor —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
9. PlayStation.Blog, "PS4 games on PS5: Your top questions
   answered" (2020-10-09) —
   <https://blog.playstation.com/2020/10/09/ps4-games-on-ps5-your-top-questions-answered/>
10. ps5-payload-dev/sdk README (commit
    `dfcd88c5b30c6afd60a8ee771e46fef23e6a6aa0`) —
    <https://github.com/ps5-payload-dev/sdk>
11. AMD BC250 Documentation, Specifications —
    <https://elektricm.github.io/amd-bc250-docs/hardware/specifications/>
12. ArabPixel/ps4-linux-loader README (mirror; commit
    `5e843ec88908521661eecebd5e814b081eae3021`) —
    <https://github.com/ArabPixel/ps4-linux-loader>
