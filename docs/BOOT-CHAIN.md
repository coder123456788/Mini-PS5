# Linux Boot Chain Research

Status as of 26 December 2026. This document records architecture and
compatibility findings from primary project sources. It contains no
exploitation procedure.

## Verdict

Linux cannot currently be booted on a PlayStation 5 Slim running firmware
14.40 using publicly supported software.

The primary `ps5-linux-loader` project lists selected PS5 Phat and Slim
firmwares from 3.00 through 13.60, and selected PS5 Pro firmwares from
11.00 through 13.60. Firmware 14.40 is not listed. The project FAQ answers
the question of support for firmware 14.00 and higher with: "No."
There is no downgrade path. [1]

A homebrew or kernel-level entry point, by itself, does not change this
verdict. Linux boot additionally requires control below the GameOS kernel:
a hypervisor escape applicable to the exact firmware, plus loader support
for that firmware and model.

## Boot architecture

The layers below are ordered from the lowest privilege boundary upward.
Where public documentation is incomplete, that uncertainty is stated
rather than filled in.

### 1. Boot ROM and secure processor

The PS5 APU contains an AMD Platform Security Processor (PSP). Public
research documentation describes the PSP as the cryptoprocessor that
executes the PS5 boot ROM, handles cryptographic operations and secure
key rings, and likely executes Secure Modules. [2]

This is the root of the normal boot chain. It is not a layer that a Linux
loader replaces: supported Linux boots are a soft-mod reached after the
console has booted its own system software, not a permanent alternate
bootloader installed in place of Sony's chain. The loader project states
that dual-boot is not available and that the process must be repeated to
boot Linux again. [1]

### 2. Hypervisor

Above the secure-processor layer, the x86 side runs under a custom
hypervisor. Public documentation describes it as a virtual machine
monitor in which the kernel and user-mode applications run as a guest
operating system, Sony's GameOS. It is the highest x86 privilege level on
the system. [3]

Its documented role is primarily virtualisation-based security for the
kernel rather than running several independent virtual machines:

- Nested page tables (second-level address translation) make the
  hypervisor the final authority on physical-memory mapping and page
  permissions; the guest kernel cannot edit the nested entries.
- Kernel text is protected by execute-only memory (`xotext`), so the
  guest cannot simply read its own kernel code.
- Writes to sensitive control-register bits (including write-protect,
  SMAP, and SMEP) and to many machine-specific registers are intercepted
  or filtered.
- The I/O memory management unit is managed from the hypervisor side,
  exposed to the guest through a small set of hypercalls.
- Guest Mode Execute Trap prevents executing lower-privileged pages in a
  higher-privileged context. [3]

Consequence for Linux: even full control of the GameOS kernel leaves the
hypervisor enforcing memory isolation underneath it. A Linux kernel needs
bare-metal control of page tables, devices, and interrupt routing, so the
hypervisor boundary must be crossed before a general-purpose kernel can
take over the machine.

### 3. GameOS kernel and user mode

The guest contains the non-secure kernel and user-mode system software and
games. This is the layer homebrew normally runs in. Reaching this layer
is necessary for any loader, but it is not sufficient for Linux boot,
because the hypervisor protections above still apply. [3]

### 4. Linux loader

The public loader describes itself as a Linux payload implementing
hypervisor exploits to run a custom bootloader, and states that it
"leverages patched HV vulnerabilities" on the listed firmwares. [1]

Three properties follow from that description:

1. **Firmware-specific.** Support is an explicit list of firmware
   versions, not a range that extends automatically to newer releases.
   A vulnerability patched in a later firmware, or offsets that differ
   between versions, means each firmware needs its own verified support.
2. **Hypervisor-dependent.** The loader's purpose is to cross the
   hypervisor boundary described above. Without an applicable
   hypervisor vulnerability for the exact firmware, the loader has no
   path to bare-metal control.
3. **Soft-mod, not persistent.** Linux is reached per boot; the internal
   SSD and PS5 OS installation are not modified, and standby/resume for
   Linux is not supported. [1]

## Why firmware 14.40 is blocked

| Requirement | State on 14.40 |
|---|---|
| Loader lists the firmware as supported | No — list ends at 13.60 [1] |
| Project intent to support 14.00+ | Explicitly no, per FAQ [1] |
| Publicly verified hypervisor escape for 14.40 | None found in primary sources |
| Downgrade to a supported firmware | Not possible [1] |
| Homebrew entry alone sufficient for Linux | No — hypervisor boundary remains |

The blocking item is therefore not storage, drivers, or a Linux image.
It is the absence of a publicly verified hypervisor escape for 14.40
combined with loader support for that firmware. Until both exist, no
amount of image preparation makes Linux boot on this console.

Preserving firmware 14.40 remains the correct posture: updating can only
move the console further from any future support window, and the loader
project confirms downgrades are impossible. [1]

## What would change the verdict

All trigger criteria together (see TRIGGER-WATCH.md), not any single announcement:
question:

1. The `ps5-linux-loader` project adds 14.40 (Slim) to its supported
   firmware list, or retracts its FAQ answer on 14.00+ support.
2. A credible primary release demonstrates a hypervisor escape explicitly
   covering 14.40 on Slim hardware, and a loader integrates it.
3. A successor project publishes equivalent support with the same
   explicit firmware and model coverage.

Claims that do **not** change the verdict on their own: a homebrew
launcher, a kernel exploit without a hypervisor escape, support for a
different firmware or model, or secondary reporting without a primary
release behind it.

## Storage and peripheral requirements (supported firmwares)

These requirements are documented for currently supported firmwares.
They describe what would be needed if 14.40 support ever arrived; they
are not a reason to buy hardware now.

### USB (required)

- USB drive of at least 64 GB; an external SSD is strongly recommended
  over a flash drive.
- Supported boot ports are the front bottom Type-C port and the rear
  Type-A ports. The front top Type-A port is USB 2.0 and not recommended
  for booting.
- USB keyboard and mouse are required (dongles supported).
- A USB WLAN adapter is optional; internal networking support depends on
  model and chipset. [1]

Even when the root filesystem lives on an M.2 SSD, a USB drive carrying
the FAT32 boot partition is still required. [1]

### M.2 SSD (optional)

- On supported firmwares from 4.00 onward, an M.2 SSD can hold a dedicated
  Linux installation. It is then exclusive to Linux and cannot be used
  for PS5 game storage at the same time.
- Firmware 3.xx has no M.2 support in the loader. [1]
- The drive itself must meet Sony's PS5 expansion requirements:
  PCIe Gen4x4 NVMe, Key M, 250 GB to 8 TB, a cooling structure
  (heatsink) fitted within the slot's size limits, and a recommended
  sequential read speed of 5,500 MB/s or faster. M.2 SATA drives are not
  supported, and Host Memory Buffer is not supported by the console. [4]

No M.2 purchase is justified for this project while 14.40 remains
unsupported.

## Deepened findings (checked 2026-12-26)

The sections below were added in a second research pass against the
primary sources listed at the end. Each claim is labelled
**Confirmed** (stated in a primary source), **Experimental**
(marked as such by its source), or **Unknown / speculation**
(not established in primary sources; recorded so it is not
mistaken for fact).

### Secure boot stages, in order

**Confirmed.** Public documentation supports this stage order for a
normal (non-Linux) boot:

1. The AMD Platform Security Processor (PSP) in the APU executes the
   PS5 boot ROM, handles cryptographic operations and secure key
   rings, and likely executes the Secure Modules. [2]
2. The PSP runs the **Secure Loader**, described by PSDevWiki as the
   Initial Program Loader on the PSP, which loads and executes
   Secure Modules and exports secure-module management services to
   the kernel through a mailbox. [5][6]
3. The x86 side then runs the hypervisor (a separately loaded
   component on system software above 2.70; integrated into the
   kernel binary at 2.70 and below) with the GameOS kernel and
   user mode as its guest. [3]

**Likely, not confirmed.** PSDevWiki describes the Secure Loader
as "likely the main loader of the Hypervisor, of the Hypervisor
Loader and of the Kernel", and the PSP as "likely" executing the
Secure Modules; the hedges are the wiki's own and are kept here.
Secure Modules exist as named services, but their load order and
verification are not documented on the pages checked. [5][6]

**Unknown.** No primary source checked gives a complete,
stage-by-stage verified account of everything between the Secure
Loader and the hypervisor starting the guest (for example the exact
role and order of the kernel boot loader / BIOS component that
PSDevWiki mentions only as a decryptable system-software part).
That gap is recorded rather than filled in. [6]

None of these stages is replaced by Linux booting: on supported
firmwares Linux is reached as a soft-mod after the console has
booted its own system software, and the process must be repeated
per boot. [1]

### Hypervisor mechanisms in detail

**Confirmed, with a version caveat.** The detailed mechanisms
below are documented by PSDevWiki under its "In-Kernel Hypervisor
(<= 2.70)" heading. They are confirmed for that documented design
and must **not** be silently extrapolated to the later
separately-loaded hypervisor, or to 14.40: whether the exact
filter lists, page-table construction and GMET configuration are
identical there is not documented on the page. The page's general
introduction (virtualisation-based security, nested paging,
control-register and IOMMU ownership) is not version-scoped in
the same way.
The hypervisor is a small virtual machine monitor whose purpose is
virtualisation-based security for the kernel, not running multiple
virtual machines or nested virtualisation. It virtualises the
kernel and user mode (GameOS) only, and is the highest x86
privilege level on the system. [3]

- **Two page-table sets.** On boot the hypervisor builds its own
  page tables (copied from the kernel's, with kernel pages
  remapped read/write and kernel text *not* execute-only, so its
  intercept handlers can read kernel text) and a second set: the
  nested page tables (NPT) for the guest. [3]
- **Nested paging / SLAT.** Guest-physical addresses are translated
  again through the NPT, making the hypervisor the final authority
  on physical-memory mapping and page permissions. The NPT live in
  hypervisor-only memory, so the guest kernel cannot edit nested
  page-table entries. [3]
- **`xotext` / execute-only memory.** In the NPT, kernel text pages
  normally carry the `xotext` bit (bit 58), so the guest can
  execute its kernel code but not read it. PSDevWiki describes
  this as apparently hardware-backed, an AMD collaboration
  referred to as an "nda feature"; the corresponding EFER bit is
  among those whose changes are masked out. [3]
- **GMET.** Guest Mode Execute Trap is enabled: executing a
  lower-privileged (user-mapped) code page in a higher-privileged
  context raises a nested page fault and crashes the system,
  rather than running the page as kernel code. [3]
- **Control-register filtering.** Writes to sensitive CR0 bits
  (paging, write-protect, numeric error, protection enable) and
  CR4 bits (SMAP, SMEP, virtual-8086 extensions) are intercepted,
  filtered, and answered with a general-protection fault injected
  into the guest. Protecting write-protect and SMAP/SMEP is what
  stops a compromised guest kernel from simply switching those
  protections off. [3]
- **MSR protection.** An MSR protection map marks which
  machine-specific registers are protected from read and/or write;
  violations generally inject a fault, while some EFER changes
  (including the `xotext` and SVM-enable bits) are silently
  dropped. [3]
- **IOMMU ownership.** The I/O memory management unit is managed
  from the hypervisor side. The documented hypercall list is
  short — a handful of calls, several of them IOMMU configuration
  (guest buffers, device enable, PASID bind/unbind, completion
  and device-table checks) — compared with the PS3 hypervisor's
  much larger interface. [3]
- **Other intercepts.** CPUID exits are handled (presumably for
  PS4 emulation) and one instruction class always faults in the
  guest. [3]

Consequence, unchanged from the summary above: control of the
GameOS kernel alone does not give bare-metal control. Page
permissions, kernel-text readability, control registers, MSRs and
device DMA translation all remain hypervisor-enforced underneath
the guest.

### How the loader hands off to Linux (supported firmwares)

**Confirmed** from the loader project's own documentation and
repository structure. This describes the architecture of the
handoff only, not any procedure for running it.

- The loader is a Linux payload that uses patched hypervisor
  vulnerabilities to run a custom bootloader; it does not include
  the entry-point exploit itself, which is a separate,
  firmware-range-specific component. [1]
- The handoff is **resume-based, not a firmware boot entry and not
  a conventional kexec from a running Linux**: on supported
  firmwares the loader stages its state, the console enters rest
  mode, and the subsequent wake resumes into the custom bootloader
  and then Linux instead of back into PS5 OS. The project
  documents rest-mode behaviour as a required part of the boot
  path, and Linux standby/resume itself as unsupported. [1]
  The repository structure reflects this design: alongside
  per-generation components there are dedicated resume-preparation
  and Linux-loading modules. [7]
- Boot configuration lives on the USB drive's FAT32 partition:
  a kernel command line file (`cmdline.txt`) and a VRAM-size file
  (`vram.txt`, 512 MB by default, which enables dynamic VRAM
  allocation) are read from there, and the root filesystem is
  selected by label, which is how an M.2 root filesystem is chosen
  while the FAT32 boot partition stays on USB. [1]
- The kernel is a stock stable kernel plus a single large patch
  file and a project configuration, maintained in the companion
  `ps5-linux-patches` repository; the loader and kernel are
  separate artefacts with separate update paths. [8]
- The internal SSD is not modified; after a Linux reboot the
  console can show its normal "wasn't turned off properly" repair
  screens, which the project describes as harmless. [1]

- The boot partition carries exactly four files the loader reads:
  the kernel image, the initial ramdisk, `cmdline.txt` and
  `vram.txt`, with built-in defaults if the latter two are absent.
  [1][14]
- The final handoff uses the **standard x86-64 Linux boot
  protocol**, not Device Tree: a zeroed `boot_params` structure
  carrying the kernel setup header, a hand-built **E820 memory
  map** (RAM, reserved, ACPI, NVS, VRAM and TMR regions, with
  Pro-specific variants), a PS5 hardware-subarchitecture marker,
  the command line and ramdisk locations, and an **ACPI RSDP**
  pointer (selected by model/kit type). The protected-mode kernel
  is copied to its load address and entered at its 64-bit startup
  entry. Functionally this resembles kexec (stage image, ramdisk
  and command line, then jump), but it is not Linux kexec: it
  runs from PS5 OS / hypervisor context via the rest-mode resume
  above. [7][14]
- Before that jump, all 16 hardware threads rendezvous, the
  non-boot threads halt, and the boot CPU clears
  virtualisation state, cleans up memory-type registers,
  disables the IOMMU and configures the VRAM carveout — i.e. the
  kernel starts on bare metal with the hypervisor no longer
  mediating it. No framebuffer is passed to the kernel; display
  comes up through the kernel's own GPU/HDMI drivers, with only
  the VRAM window pre-configured. [7]

**Unknown.** Whether the ACPI tables behind the RSDP are Sony's
untouched tables or patched in place, and how secondary CPUs are
brought up inside Linux (presumably via ACPI tables, unconfirmed
from these sources), are not established. Offset tables for some
firmware versions exist in the loader source without those
versions appearing in the README support list; their presence is
not support and is not treated as such here. [1][7]

### Firmware-specific support structure

**Confirmed.** Support is not a version range that extends itself:

- The README lists exact firmware versions per model, with gaps
  (for example nothing is listed between 7.61 and 11.00 for
  Phat/Slim), and M.2 support itself is firmware-dependent
  (absent on 3.xx, present from 4.00). [1]
- The repository is organised per firmware generation: separate
  components exist for the 03/04, 05/06, 06/07, 11.60 and 13.xx
  generations, plus a central offsets module and a firmware
  identification module. Adding a firmware means adapting the
  existing work to that firmware's offsets and routing, reusing a
  generation's path where one exists. [7][9]
- The project's own contribution rules define what "supported"
  means: a firmware is only claimed working after booting to
  Linux on that exact firmware on retail hardware, with display,
  USB, Wi-Fi, Bluetooth, Ethernet and audio checked; offline
  offset checks are explicitly not a test, and devkit results do
  not prove retail behaviour. [9]

### What changed between 13.60 and 14.xx

**Confirmed.**

- The loader FAQ answers support for firmware 14.00 and higher
  with "No", and gives no reason in the FAQ itself. The README's
  framing is that the project leverages *patched* hypervisor
  vulnerabilities. [1]
- PSDevWiki's vulnerability summary states that the
  hypervisor vulnerability behind the high-firmware (13.60-era)
  chain "seems patched on PS5 System Software 14.00 or 14.10,
  because Nested Page Tables no longer map the Hypervisor's own
  physical memory", with the patched line reading "Yes since PS5
  FW 14.00 or 14.10. Working on PS5 FW 13.60." [10]

**Unknown / unresolved in primary sources.**

- The exact firmware that closed the hole is **not pinned down**:
  PSDevWiki hedges between 14.00 and 14.10 and says the SLAT
  relation "may" explain it. "Patched in 14.00" should not be
  written as settled fact.
- One PSDevWiki table marks 14.00–14.10 as hypervisor-capable but
  Linux-incapable, which sits awkwardly next to the patched
  statement above; neither page reconciles the two, and Linux is
  marked unavailable either way. [11]
- The same table's 14.20–14.42 row (which includes 14.40) marks
  both hypervisor and Linux unavailable. [11] No primary source
  checked describes 14.40's hypervisor state individually, so
  anything beyond that table row is inference from version
  ordering, not a sourced fact — which is exactly why this project
  preserves 14.40 and watches primary sources instead of assuming.
  Full verification record: `docs/ps5/PREREQUISITES.md`.

### Model differences that matter for boot (Phat / Slim / Pro)

**Confirmed.**

- **APU.** Phat and Slim share the Oberon APU (8 Zen 2 cores /
  16 threads, RDNA 2 GPU with 36 working compute units, 16 GB
  GDDR6 of which about 14 GB is usable by Linux). "Prospero" is
  the PS5 platform codename, not the APU. The Pro's GPU
  ("Viola") has 60 compute units, but under Linux that is only
  reached with GPU firmware the loader obtains on the firmware
  versions it has offsets for (noted for 13.00, 13.20 and 13.60);
  otherwise it falls back to 36. [1][12][13]
- **Supported firmware differs by model.** Phat/Slim are listed
  from 3.00; Pro only from 11.00, both ending at 13.60. [1]
- **Wireless varies by unit, not just model.** The PS5 Linux wiki
  lists Marvell IW620 on most original PS5s, MediaTek MT7961 on
  most Slims, and MediaTek MT7925 on Pro, with the southbridge
  revision also varying unit-to-unit. **Source conflict:** the
  loader FAQ simplifies this to Marvell (Phat/Slim) and MT7925
  (Pro) and does not mention MT7961 Slims. Neither statement is
  treated here as the whole story for Slim. [1][12]
- **HDMI encoder varies by unit.** FLAVA3 in most consoles,
  VERDE in some later models (not Pro); the wiki lists different
  mode ceilings per encoder, while the loader README is more
  conservative (4K60 headline, some monitors failing at
  1440p/2160p or HDMI audio). Which encoder a given Slim has is
  a per-unit property, so one unit booting does not prove the
  display matrix. [1][12]

**Experimental** (the wiki's own marking, supported firmwares):
40-CU GPU unlock on Phat/Slim, 4K120 output, USB-C DisplayPort,
warm reboots, and suspend-to-idle outside one distribution.
HD Audio coprocessor status is unknown on all models. [12]

### What future 14.40 support would technically need

**Inference from the loader's structure — not a project roadmap.**
The project's stated position remains "No" for 14.00 and higher.
[1] A hypothetical 14.40 port would need, at minimum:

1. A public entry chain for exactly 14.40, since the loader
   depends on separate, firmware-range-specific entry components.
   (A 14.40 homebrew entry exists; see `docs/TRIGGER-WATCH.md`.
   It is necessary but nowhere near sufficient.)
2. A **new hypervisor bypass** applicable to 14.40. The current
   vulnerabilities are described as patched, and PSDevWiki
   reports the 13.60-era one closed by 14.00/14.10. New offsets
   alone cannot revive a patched vulnerability. [1][10]
3. Per-firmware offset data and a kernel/hypervisor component
   variant for the 14.xx generation, following the repository's
   per-generation layout, including re-validation of the
   rest-mode/resume handoff on 14.40. [7][9]
4. Memory-map and I/O re-validation per model; Pro support
   specifically required an E820 memory map and I/O fix, so this
   cannot be assumed to carry over. [1]
5. Model-specific extras re-done where relevant: Viola GPU
   firmware offsets for Pro (currently noted only for
   13.00/13.20/13.60) and the Bluetooth pairing-export registry
   layout (documented as tested on 13.60 only). [1]
6. Retail-hardware testing on the exact firmware and model,
   across the per-unit variations above (HDMI encoder, wireless
   chip, southbridge revision), with the project's own
   display/USB/Wi-Fi/Bluetooth/Ethernet/audio checklist — offline
   checks and devkit results do not count as support. [9]
7. The upstream README firmware list and FAQ changing to match.
   Until then, the documented position is unsupported, and the
   trigger criteria in `docs/TRIGGER-WATCH.md` define how this
   project would recognise a real change.

## Research rules for this project

- Verify compatibility from primary sources; never assume a firmware is
  supported because a neighbouring version is.
- Separate confirmed facts, experimental results, and speculation.
- Preserve firmware 14.40; do not update the console.
- Test off-console first. Homebrew development in this repository does
  not depend on Linux boot being available.

## Sources

1. ps5-linux-loader project README and FAQ (checked 2026-12-26 at
   commit `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`) —
   <https://github.com/ps5-linux/ps5-linux-loader>
2. PS5 Developer Wiki, AMD Platform Security Processor —
   <https://www.psdevwiki.com/ps5/index.php?title=AMD_Platform_Security_Processor&oldid=4405>
3. PS5 Developer Wiki, Hypervisor —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
4. Sony M.2 SSD requirements, as summarised from PlayStation support
   documentation — verify against the live PlayStation support page
   before any purchase.
5. PS5 Developer Wiki, Secure Loader —
   <https://www.psdevwiki.com/ps5/index.php?title=Secure_Loader&direction=prev&oldid=4046>
6. PS5 Developer Wiki, Vulnerabilities (secure-loader / PSP section) —
   <https://www.psdevwiki.com/ps5/index.php?title=Vulnerabilities&direction=prev&oldid=3656>
7. ps5-linux-loader repository structure (`include/` module layout,
   per-generation components) at the commit in [1] —
   <https://github.com/ps5-linux/ps5-linux-loader>
8. ps5-linux-patches repository README (kernel patch set and
   configuration) — <https://github.com/ps5-linux/ps5-linux-patches>
9. ps5-linux-loader contribution rules (what counts as a supported
   firmware) —
   <https://github.com/ps5-linux/ps5-linux-loader/blob/main/docs/CONTRIBUTING.md>
10. PS5 Developer Wiki, Vulnerabilities (hypervisor patch status) —
    <https://www.psdevwiki.com/ps5/Vulnerabilities>
11. PS5 Developer Wiki, Serial Number guide (firmware capability
    table) — <https://www.psdevwiki.com/ps5/Serial_Number_guide>
12. PS5 Linux Wiki, Hardware status —
    <https://wiki.ps5-linux.eu/getting-started/hardware/>
13. PS5 Developer Wiki, Codenames —
    <https://www.psdevwiki.com/ps5/index.php?title=Codenames&oldid=3223>
14. PS5 Linux Wiki, loader and kernel-source pages —
    <https://wiki.ps5-linux.eu/getting-started/loader/> and
    <https://wiki.ps5-linux.eu/choose/kernel-sources/>
