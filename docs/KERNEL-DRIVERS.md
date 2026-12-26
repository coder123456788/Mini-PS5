# Kernel and Driver Set (Supported Firmwares)

Status as of 26 December 2026. Primary sources only: the `ps5-linux`
project repositories (`ps5-linux-loader`, `ps5-linux-patches`,
`ps5-linux-image`) at the commits cited below. This document describes
what the kernel and drivers do on firmwares the project supports. It
contains no exploitation procedure, and nothing in it is a claim about
firmware 14.40.

## Verdict for this console

**Blocked on 14.40.** The loader supports selected PS5 Phat/Slim
firmwares 3.00–13.60 and selected PS5 Pro firmwares 11.00–13.60, and
its FAQ answers support for firmware 14.00 and higher with "No."
Downgrading is not possible. [1] Every driver statement below therefore
describes supported firmwares only; whether the same driver set would
work unchanged on 14.40 is unknown, not a hypothesis this project
relies on. See `docs/BOOT-CHAIN.md` for the boot-chain reasoning.

## Kernel identity and configuration

Verified from the patch repository:

- The kernel is stock stable Linux plus one patch file
  (`linux.patch`) and one configuration file (`.config`), both in
  `ps5-linux-patches`. The documented build checks out the stable tag
  named in the first line of `.config`, applies the patch, and copies
  the config in. [2]
- At the commit checked for this document, `.config` is a
  **Linux/x86 7.3.3** configuration. The version moves with the patch
  set, so 7.3.3 is a snapshot, not a permanent property. [3]
- Updates are distributed as `.deb` / `.pkg.tar.zst` packages from the
  patch repository. The loader README warns against letting a distro
  package upgrade replace the PS5 kernel with a stock one (it
  recommends holding the stock kernel packages). [1]
- Default kernel command line shipped in the image builder:
  `root=LABEL=<distro> rw rootwait console=ttyTitania0 console=tty0
  video=DP-1:1920x1080@60 mitigations=off idle=halt preempt=full`.
  It lives in `cmdline.txt` on the FAT32 boot partition and is
  user-editable. Note `mitigations=off` is the shipped default. [4][1]

Selected `.config` values at the checked commit (verified; `=y` is
built-in, `=m` is a loadable module) [3]:

| Area | Config |
|---|---|
| GPU | `CONFIG_DRM_AMDGPU=m`, `CONFIG_HSA_AMD=y` |
| CPU frequency | `CONFIG_CPU_FREQ=y`, default governor `schedutil`, `CONFIG_X86_AMD_PSTATE=y`, `CONFIG_X86_ACPI_CPUFREQ=y` |
| Audio | `CONFIG_SND_HDA=m`, `CONFIG_SND_HDA_INTEL=m`, `CONFIG_SND_HDA_CODEC_HDMI=m` |
| Storage | `CONFIG_BLK_DEV_NVME=m`, `CONFIG_USB_STORAGE=y`, `CONFIG_USB_UAS=y`, `CONFIG_EXT4_FS=y`, `CONFIG_VFAT_FS=y` |
| USB host | `CONFIG_USB_XHCI_HCD=y`, `CONFIG_USB_XHCI_PCI=y` |
| Wi-Fi | `CONFIG_CFG80211=m`, `CONFIG_MAC80211=m`, `CONFIG_MWIFIEX=m` (PCIe variant not set), `CONFIG_MT7925E=m` |
| Bluetooth | `CONFIG_BT=m`, `CONFIG_BT_MTK=m`, `CONFIG_BT_INTEL=m` |
| Controller | `CONFIG_HID_PLAYSTATION=m` |
| IOMMU / suspend | `CONFIG_AMD_IOMMU=y`, `CONFIG_SUSPEND=y`, hibernation not set |

A config symbol being enabled proves the driver is compiled; it does
not by itself prove the corresponding PS5 hardware works. The sections
below separate the two.

## GPU: amdgpu, HDMI, VCN

Verified:

- HDMI 4K60 video and audio output is a headline feature; 1080p,
  1440p and 2160p at 60 Hz are "broadly supported," with 1440p@120 Hz
  confirmed only on one named Dell monitor. [1]
- Hardware video decode/encode/transcode (VCN) works via VAAPI.
  Decode: H.264, HEVC Main/Main 10, VP9 Profile 0/2, VC-1, MPEG-2.
  Encode: H.264, and HEVC with I-frames only. [1]
- The HDMI port appears as `DP-1` in DRM. The patch set adds module
  options including `amdgpu.force_1080p=1` (1080p60 only, for black
  screens), HDMI FRL/VRR/ALLM/HDCP controls, and extended modes.
  HDCP state set in PS5 OS carries over into Linux. [2]
- GPU clock/temperature sensors are exposed by a PS5-specific option
  (`amdgpu.ps5_sensors`, on by default); a full amdgpu SMU driver
  showing correct frequency/temperature on the base PS5 is still on
  the TODO list. [2]
- A full GPU reset does not work on the PS5: the default
  `amdgpu.gpu_recovery=-1` resets a hung queue only, never the whole
  GPU. [2]
- VRAM size is set by `vram.txt` on the FAT32 partition; the default
  512 MB (`0x20000000`) enables dynamic VRAM allocation. [1][4]
- Graphical glitches in games have a documented workaround
  (`RADV_DEBUG=nohiz`, shared with AMD BC-250 practice). [1]

Known GPU/display bugs (project-listed): HDMI audio does not work on
some monitors; HDMI 1440p/2160p output does not work on some monitors;
some monitors black-screen with a `video=DP-1:` parameter set; monitor
hot-swap may work but does not change resolution automatically; VCN
HEVC encode has corrupt chroma with P-frames (use I-frame-only or
H.264). [1][2]

## CPU frequency, fan, power

Verified:

- The loader advertises 8 cores / 16 threads at 3.5 GHz and a GPU at
  2.23 GHz. A userspace tool (`ps5_control` in `ps5-linux-tools`)
  toggles CPU boost to 3500 MHz, GPU boost to 2230 MHz, and the fan
  curve; the project instructs always enabling the fan with boost.
  [1]
- The patch set adds a GPU frequency temperature limit
  (`ps5_gpufreq.temp_limit`, default 85 °C, live-adjustable), an RTC
  driver, and fan-table restore options. [2]
- Rest mode (S3) is experimental in the patch set: offered only with
  an opt-in command-line flag on supported firmwares, tested only on
  a base PS5 on 12.00 and Pro on 11.20/13.20, with explicit
  "expect it to not work properly" wording. The loader FAQ still
  describes standby/resume as unsupported, so treat rest mode as
  experimental, not a feature. [2][1]

Unknown: the shipped `.config` enables generic cpufreq machinery
(`schedutil` default, AMD P-state, ACPI cpufreq) [3], but the official
READMEs document clock control through the boost tool, not through a
cpufreq governor. Whether governor-driven scaling actually changes
PS5 core clocks on supported firmwares is **not verified** by the
primary sources checked here and should not be assumed.

## Ethernet, Wi-Fi, Bluetooth

Verified:

- Ethernet works on all models via a custom `gbe` driver. [1]
- Wi-Fi: Marvell chipsets on Phat/Slim and MediaTek MT7925 on Pro are
  supported; the FAQ says both work out of the box with included
  firmware. [1] The same README's first-boot section additionally
  describes installing a separate `ps5-linux-mwifiex` driver when the
  Marvell chip (PCI ID `1b4b:2b56`) is present, and the config has
  `CONFIG_MWIFIEX=m` with the PCIe variant unset while
  `CONFIG_MT7925E=m`. [1][3] These statements are in tension; which
  path a given Slim needs is **unresolved** from the READMEs alone.
- A USB WLAN adapter remains listed as optional hardware, i.e. a
  fallback if internal Wi-Fi misbehaves. [1]
- Internal Bluetooth works via a custom `xhci` driver; DualSense
  works over internal Bluetooth or a USB dongle. The loader exports
  PS5 OS classic Bluetooth pairings for BlueZ import, tested on
  firmware 13.60 with DualSense and DualSense Edge; unsupported LE
  records are skipped. IW620 Bluetooth quirks have dedicated
  `btusb` module options in the patch set. [1][2]
- All USB ports are usable for peripherals; USB keyboard/mouse
  (including dongles) are required hardware. [1]

## Audio

Verified: HDMI audio output is part of the 4K60 feature claim, and
the config builds the HDA stack with the HDMI codec as modules. [1][3]
Known bug: HDMI audio output does not work on some monitors. [1][2]
Unknown: analogue/USB audio behaviour is not documented in the
primary sources checked; do not assume a headphone-jack path.

## Storage drivers

Verified:

- M.2 SSD can be a dedicated Linux partition on supported firmwares
  from 4.00 onward; on 3.xx it is unsupported because the console
  fails to boot with it attached. `CONFIG_BLK_DEV_NVME=m`. [1][3]
- USB storage is built-in (`CONFIG_USB_STORAGE=y`, `CONFIG_USB_UAS=y`)
  with xHCI built-in, consistent with booting the root filesystem
  from USB. [3]
- The Blu-ray drive is usable via a custom `ahci` driver. Note
  `CONFIG_SATA_AHCI` is not set in the shipped config, so this is the
  project's own driver path, not the stock AHCI driver. [1][3]
- The internal SSD / PS5 OS installation is not modified by Linux
  boot; the project does not claim the internal drive as usable Linux
  storage. [1]
- ext4 and VFAT are built-in, matching the ext4 rootfs + FAT32 boot
  partition layout in `docs/BOOT-MEDIA.md`. [3]

## Other known bugs (project-listed)

- Screen saver does not work properly (the loader recommends
  disabling it). [1][2]
- A "Repairing / wasn't turned off properly" screen after reboot is
  expected and described as harmless. [1]
- Wired/WLAN connections may need a disable/re-enable cycle on first
  boot to get connectivity. [1]

## Verified vs unknown

Verified (primary sources, supported firmwares ≤13.60): kernel is
stable Linux + `linux.patch` + shipped `.config` (7.3.3 at the checked
commit); amdgpu with HDMI 4K60 and VCN VAAPI; custom Ethernet,
Bluetooth-via-xHCI and BD-drive drivers; Marvell/MediaTek Wi-Fi
support claims; NVMe M.2 rootfs from 4.00; USB storage/UAS/xHCI;
boost/fan tooling; the bug lists above.

Unknown or unresolved:

- Anything about 14.40. No driver statement here transfers to it.
- Whether cpufreq governors actually scale PS5 CPU clocks (config
  enables the machinery; READMEs document only the boost tool).
- Whether a given Slim's Marvell Wi-Fi works out of the box or needs
  the separate mwifiex install (README statements conflict).
- Analogue/USB audio, and internal-SSD access from Linux (not claimed
  by the project).
- Rest mode reliability beyond the three tested firmware/model
  combinations.

Hypothesis (labelled, not relied on): if 14.40 support ever arrived
through the same loader architecture, most of this driver set would
plausibly carry over because it targets the SoC, not the firmware.
That is speculation until a primary source lists 14.40 as supported.

## Sources

Checked 26 December 2026.

1. ps5-linux/ps5-linux-loader README (commit
   `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`):
   https://github.com/ps5-linux/ps5-linux-loader
2. ps5-linux/ps5-linux-patches README (commit
   `ec8fd5ca7af92346b32c7c92173c47385d9dc66c`):
   https://github.com/ps5-linux/ps5-linux-patches
3. ps5-linux/ps5-linux-patches `.config` at the same commit
   (Linux/x86 7.3.3).
4. ps5-linux/ps5-linux-image README and `boot/cmdline.txt` /
   `boot/vram.txt` (commit `2a1b22ada418ed1d1a1e27f352106be4b83c25ff`):
   https://github.com/ps5-linux/ps5-linux-image
