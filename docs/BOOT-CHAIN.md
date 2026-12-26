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

Any one of the following, verified in a primary source, reopens the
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

## Research rules for this project

- Verify compatibility from primary sources; never assume a firmware is
  supported because a neighbouring version is.
- Separate confirmed facts, experimental results, and speculation.
- Preserve firmware 14.40; do not update the console.
- Test off-console first. Homebrew development in this repository does
  not depend on Linux boot being available.

## Sources

1. ps5-linux-loader project README and FAQ —
   <https://github.com/ps5-linux/ps5-linux-loader>
2. PS5 Developer Wiki, AMD Platform Security Processor —
   <https://www.psdevwiki.com/ps5/index.php?title=AMD_Platform_Security_Processor&oldid=4405>
3. PS5 Developer Wiki, Hypervisor —
   <https://www.psdevwiki.com/ps5/index.php?title=Hypervisor>
4. Sony M.2 SSD requirements, as summarised from PlayStation support
   documentation — verify against the live PlayStation support page
   before any purchase.
