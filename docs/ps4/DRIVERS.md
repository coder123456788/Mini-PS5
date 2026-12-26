# PS4 Linux driver audit (Mini PS4)

Driver status for the PS4 Linux test host used by this project, and
safe read-only commands to re-check each subsystem on that machine.
This document describes an existing setup only. It contains no
exploit, payload, or installation procedure, and nothing in it
transfers to the PS5 research target, which remains on firmware
14.40 with no publicly supported Linux boot path.

Status labels:

- **Verified (local)** — observed on the recorded setup below.
- **Verified (upstream)** — stated by a primary source cited here for
  the same kernel line or hardware family; not yet re-measured
  locally.
- **Hypothesis** — inferred, not confirmed by a recorded test.
- **Unknown** — no local record and no primary-source statement
  specific enough to rely on.

## Recorded setup

| Item | State | Status |
|---|---|---|
| Console | PS4 Slim CUH-2116A, Belize2 A0 southbridge | Verified (local) |
| Firmware | 13.50. Stay on this firmware; do not update. | Verified (local) |
| Homebrew environment | GoldHEN (state only; no deployment steps documented) | Verified (local) |
| Linux loader | 512 MB variant | Verified (local) |
| Display | RGB Range Limited; KDE Plasma at 1920x1080 @ 60 Hz | Verified (local) |
| Boot arguments | No active `bootargs.txt`; part of the known-good configuration | Verified (local) |
| Kernel | 7.3.4-Strawberry line | Verified (local) |
| Userspace | Mini PS4, Arch-based | Verified (local) |
| Root filesystem | `linux.img`, 250 GiB, internal storage | Verified (local) |

Note on identification: the CUH-21xx model number alone does not
determine the southbridge; that chassis shipped with Belize2 or
Baikal depending on motherboard. [4][5] The Belize2 A0 identification
above is the recorded local state, not an inference from the model
number. Re-confirming it from Linux is one of the checks below.

The 512 MB loader choice is consistent with current guidance: since
kernel 7.3.4, dynamic VRAM allocation (GTT) is enabled, so larger
fixed-VRAM loader variants are no longer recommended. [2]

## Status summary

| Subsystem | Local status | Upstream status (7.3.4-Strawberry) |
|---|---|---|
| GPU (Liverpool) / Mesa | Working, 1080p60 desktop | Vulkan, OpenGL, compute, GPU reset, dynamic VRAM [1] |
| Southbridge (Belize2) | Boots and runs the desktop | One kernel for Aeolia, Belize, Baikal; tested on every southbridge and model [1] |
| Wi-Fi | Working | Marvell and MediaTek radios supported [1] |
| Bluetooth | **Not working** in Mini PS4 | Marvell and MediaTek Bluetooth supported [1] |
| Ethernet | Unknown (not recorded locally) | `sky2` driver on Aeolia and Belize [1] |
| Audio | Unknown (not recorded locally) | HDMI audio and USB audio [1] |
| USB | Working (wired controller, see below) | USB 3 at 5 Gbit/s [1] |
| DualShock 4 | Working wired, including typing input | Not stated for this kernel in the sources checked |
| Hardware video | Unknown locally | UVD decode and VCE encode on Slim [1][3] |

## GPU: Liverpool and mesa-ps4

- **Verified (local):** the Liverpool GPU drives the KDE Plasma
  desktop at 1920x1080 @ 60 Hz through the PS4-patched Mesa stack
  (`mesa-ps4`, with `libdrm-ps4` and `xf86-video-amdgpu-ps4` as the
  matching Arch packages). [3]
- **Rule:** do not remove or replace `mesa-ps4` with stock Arch Mesa,
  and do not let a system update do so silently. The PS4 graphics
  packages contain console-specific modifications; the Arch driver
  set is distributed as its own repository precisely so updates keep
  the patched stack. [3] Before any package transaction that lists
  Mesa, libdrm, or the amdgpu Xorg driver, stop and check which
  variant would be installed.
- **Verified (upstream):** the 7.3.4 kernel advertises Vulkan,
  OpenGL, compute, GPU reset, and dynamic VRAM, and notes the Pro
  works "with stock mesa". [1] Whether stock Mesa is sufficient on
  this Slim/Belize2 combination is **unknown**; the local working
  configuration is `mesa-ps4`, and that is the configuration to
  preserve. The upstream statement is not a reason to swap packages
  on a working system.
- **Verified (local):** some DXVK titles need additional
  compatibility libraries supplied ahead of the system libraries
  (for example via an `LD_LIBRARY_PATH` prefix for that title) to
  start correctly. This is a per-title userspace workaround; it does
  not involve replacing `mesa-ps4`, and the exact library set is
  title-specific. **Unknown:** which titles need it beyond the ones
  already observed.
- **Verified (upstream):** hardware video decode (UVD) and encode
  (VCE) are enabled by the Strawberry 7.3.x kernel on Slim consoles;
  decode covers MPEG-2, VC-1, and H.264, and H.264 encode is
  constant-QP only (CBR/VBR are rejected by the kernel). [3]
  **Unknown:** whether this is exercised and working in the local
  Mini PS4 userspace; `vainfo` below settles it.
- **Verified (upstream):** no HDR or deep-colour output yet, and 4K
  output is Pro-only. [1] The local 1080p60, RGB Limited
  configuration sits inside the supported envelope. HDR and Deep
  Color should stay off in console settings, as enabling them can
  result in no video output under Linux. [6]

## Southbridge: Belize2

- **Verified (upstream):** the southbridge connects the slower parts
  of the console — USB, Ethernet, Wi-Fi, storage, and power
  controls — so Linux support depends on it more than on the model
  name. [5] PSDevWiki records Belize2 (CXD90046GG) on some 2100
  chassis motherboards. [4]
- **Verified (upstream):** kernel 7.3.4 is a single build for
  Aeolia, Belize, and Baikal across fat, Slim, and Pro models,
  replacing the older per-southbridge kernels. [1][2] Belize2 is
  handled by the Belize path; there is no separate Belize2 kernel.
- **Hypothesis:** because one kernel now covers all southbridges,
  southbridge-specific driver gaps on this machine are more likely
  to be userspace configuration or firmware-file issues than missing
  kernel support. The Bluetooth gap below is the current example.
  This is a diagnostic prior, not a finding.

## Wi-Fi

- **Verified (local):** Wi-Fi works in Mini PS4.
- **Verified (upstream):** 7.3.4 supports both radio families found
  in Slim consoles — Marvell (88W8897 in some units) and MediaTek
  MT7668 (in others) — including a Marvell firmware fix. [1][7]
- **Unknown:** which radio this console has. The model number does
  not determine it. The SDIO device listing below identifies it
  without opening the console; record the result here once known,
  since driver and firmware troubleshooting differ by family.

## Bluetooth

- **Verified (local):** Bluetooth does not work in Mini PS4.
- **Verified (upstream):** the same kernel line claims working
  Bluetooth for both Marvell and MediaTek radios. [1]
- **Unknown:** why the local system diverges. Candidate causes, all
  **hypotheses** until checked: the Bluetooth service or firmware
  files are absent from the userspace image, the radio is
  soft-blocked, or the specific radio/kernel pairing needs a fix
  that postdates the local build. Do not conclude the hardware is
  unsupported; upstream evidence points the other way. The checks
  below separate "no adapter seen by the kernel" from "adapter seen
  but service down", which decides where to look next.
- **Verified (local):** the DualShock 4 works wired (below), so
  Bluetooth is not on the critical path for controller input.

## Ethernet

- **Unknown (local):** wired Ethernet has not been recorded as
  tested on this machine; Wi-Fi is the known-working network path.
- **Verified (upstream):** on Aeolia and Belize the Ethernet driver
  is `sky2`; full-gigabit operation is claimed for Baikal, not
  explicitly for Belize. [1] **Unknown:** the negotiated speed and
  throughput ceiling on Belize2.
- **Verified (upstream, other southbridge):** Aeolia Ethernet can
  keep one CPU core busy, with a fix in progress. [1] This is
  recorded for Aeolia, not Belize2; do not assume it applies here,
  but if wired networking is ever tested locally, CPU load during
  transfer is worth one observation.

## Audio

- **Unknown (local):** audio output has not been recorded as tested
  in Mini PS4.
- **Verified (upstream):** HDMI audio and USB audio work on
  7.3.4. [1] No analogue output path is claimed in the sources
  checked, and the Slim has no optical output to test.
- The `aplay -l` check below shows whether the kernel exposes the
  HDMI codec; a listed device with no sound points at userspace
  routing (PipeWire/PulseAudio sink selection), while no device at
  all points at the kernel/driver layer.

## USB and DualShock 4

- **Verified (local):** a wired DualShock 4 works, including
  Steam Deck-style typing input. This proves USB host, HID input,
  and the controller path end to end on at least one port.
- **Verified (upstream):** USB 3 operates at 5 Gbit/s on 7.3.4, and
  UAS is used on Aeolia and Belize (Baikal USB 3 storage runs
  without UAS). [1][6]
- **Unknown:** per-port behaviour (front versus rear, hub use,
  storage throughput) on this console; not recorded locally.
- **Hypothesis:** Bluetooth controller pairing would work if the
  Bluetooth gap above is resolved, since the wired HID path and
  upstream Bluetooth both work. Untested; wired remains the
  supported configuration.

## Known bugs and limits

| Issue | Scope | Status |
|---|---|---|
| Bluetooth non-functional in Mini PS4 despite upstream support | This machine | Verified (local); cause unknown |
| No HDR or deep-colour output; HDR/Deep Color console settings can blank Linux video | All PS4 Linux | Verified (upstream) [1][6] |
| 4K output is Pro-only | Slim | Verified (upstream) [1] |
| H.264 hardware encode accepts constant QP only; CBR/VBR rejected | Strawberry 7.3.x | Verified (upstream) [3] |
| Some DXVK titles need per-title compatibility libraries; replacing `mesa-ps4` is not the fix | This machine | Verified (local) |
| Aeolia Ethernet can saturate one CPU core | Aeolia only; not recorded on Belize2 | Verified (upstream) [1] |
| Stock Mesa sufficiency claimed for Pro; unproven for this Slim | This machine | Unknown [1] |

## Read-only checks

Run these in a terminal inside Mini PS4. Every command here only
reads state: none installs, removes, or reconfigures anything, and
none needs `sudo` except where noted. Run one subsystem at a time.
If a command fails or its output contradicts the status above, run
the paired `grep` command and keep both outputs together; the log
lines are what make a failure report actionable.

Privacy: network and Bluetooth output can contain IP addresses, MAC
addresses, network names, and hostnames. Redact those before
sharing any output outside this project.

### Baseline

```bash
uname -r
cat /proc/cmdline
lsblk
```

Expected: a 7.3.4-Strawberry kernel string and the 250 GiB
`linux.img` backing the root filesystem. On failure:

```bash
journalctl -k -b --no-pager | grep -iE 'error|fail|firmware'
```

### GPU and Mesa

```bash
lspci -nnk | grep -A3 -iE 'vga|display'
glxinfo -B
vulkaninfo --summary
vainfo
pacman -Q mesa-ps4 libdrm-ps4 xf86-video-amdgpu-ps4
```

Expected: the Liverpool GPU bound to `amdgpu`, hardware-accelerated
OpenGL/Vulkan renderers (not `llvmpipe`), VA-API entrypoints if
hardware video is active, and the three `-ps4` packages installed.
`pacman -Q` failing on a package means it is absent — record that
before changing anything. On failure:

```bash
journalctl -k -b --no-pager | grep -iE 'amdgpu|drm|gpu|vram|gtt'
```

### Southbridge

```bash
lspci -nn | grep -i 104d
ls /sys/bus/sdio/devices
```

Expected: Sony (`104d`) southbridge functions on the PCI bus, and
SDIO devices for the wireless radio. The SDIO IDs identify the
Wi-Fi/Bluetooth chip family (Marvell versus MediaTek). On failure:

```bash
journalctl -k -b --no-pager | grep -iE 'belize|aeolia|baikal|sdio|mmc'
```

### Wi-Fi

```bash
nmcli general status
nmcli device status
iw dev
lsmod | grep -iE 'mwifiex|mt76|brcm'
```

Expected: a wireless device in a connected state and a loaded
driver module matching the radio family. These commands do not scan
or reconnect. On failure:

```bash
journalctl -b --no-pager | grep -iE 'wlan|wifi|mwifiex|mt76|firmware'
```

### Bluetooth

```bash
rfkill list
bluetoothctl show
lsmod | grep -iE 'bluetooth|btusb|hci'
```

Expected on a working system: no soft/hard block, and
`bluetoothctl show` reporting a powered controller. On this machine
the expected result today is failure; which command fails first is
the diagnostic. `rfkill` showing a block, `bluetoothctl` reporting
no controller, and a missing module are three different problems.
On failure:

```bash
journalctl -b --no-pager | grep -iE 'bluetooth|hci|btusb|firmware'
```

### Ethernet

```bash
ip -brief link
ethtool eth0
lsmod | grep -i sky2
```

Expected: an `eth0` interface; `ethtool` reports link state and
negotiated speed if a cable is connected (it may report no link
with no cable, which is not a driver failure). Redact the MAC
address in `ip` output before sharing. On failure:

```bash
journalctl -k -b --no-pager | grep -iE 'sky2|eth0|link'
```

### Audio

```bash
aplay -l
cat /proc/asound/cards
pactl info
wpctl status
```

Expected: an HDMI audio card in `aplay -l` and a matching sink in
the sound server. `pactl` or `wpctl` failing while `aplay -l`
succeeds means the kernel side is present and the issue is
userspace routing. On failure:

```bash
journalctl -b --no-pager | grep -iE 'snd|hda|hdmi.*audio|alsa|pipewire'
```

### USB and DualShock 4

```bash
lsusb
lsusb -t
ls -l /dev/input/by-id
```

Expected: the wired DualShock 4 in `lsusb`, its speed in the tree
view, and an input device entry while it is connected. On failure
(controller connected but absent):

```bash
journalctl -k -b --no-pager | grep -iE 'usb|hid|dualshock|sony'
```

## Open questions

- Which wireless radio (Marvell 88W8897 or MediaTek MT7668) is in
  this console? One SDIO listing answers it.
- Why is Bluetooth down locally when upstream 7.3.4 supports it:
  missing service, missing firmware, rfkill state, or a
  radio-specific kernel issue?
- Does HDMI audio enumerate and play in Mini PS4, and at what sample
  rates?
- What speed does wired Ethernet negotiate on Belize2, and is CPU
  load during transfer normal?
- Is hardware video (UVD/VCE) active in the local userspace
  (`vainfo` entrypoints present)?

## Sources

Checked 26 December 2026.

1. Strawberry kernel 7.3.4 release post by rmux (kernel maintainer),
   PS4Linux forums: https://ps4linux.com/forums/d/448/2
   Source tree: https://gitlab.com/rmuxnet/linux/-/tree/ps4/7.3.4
2. DionKill PS4 Linux tutorial, kernel list (7.3.4 recommended for
   Aeolia/Belize/Baikal; dynamic VRAM note):
   https://dionkill.github.io/ps4-linux-tutorial/kernels
3. DionKill PS4 Linux tutorial, post-installation (Arch `mesa-ps4`
   package set and update caution; Strawberry hardware video):
   https://dionkill.github.io/ps4-linux-tutorial/postinstall.html
4. PSDevWiki, Southbridge (Belize2 labelling and chassis table):
   https://www.psdevwiki.com/ps4/index.php?title=Southbridge&direction=prev&oldid=282339
5. Linux psX compatibility page (southbridge role; model number
   does not determine southbridge): https://linux.mrz.sh/compatibility/
6. DionKill PS4 Linux tutorial, setup (RGB range, HDR/Deep Color,
   UAS by southbridge):
   https://dionkill.github.io/ps4-linux-tutorial/setup.html
7. feeRnt/ps4-linux-12xx README (Marvell 88W8897 and MT7668 radio
   distribution across models): https://github.com/feeRnt/ps4-linux-12xx/
