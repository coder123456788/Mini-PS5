# Hardware Compatibility

PlayStation 5 Slim hardware and its Linux driver status on supported
firmwares. Checked 2026-12-26 against the primary `ps5-linux-loader`
README and the PS5 Linux Wiki hardware page.

## Console specification (PS5 Slim)

| Component | Specification |
|---|---|
| APU | AMD Oberon (custom, CPU + GPU + memory controller on one die) |
| CPU | 8-core / 16-thread AMD Zen 2, variable frequency up to 3.5 GHz |
| GPU | AMD RDNA 2, 36 compute units, up to 2.23 GHz, 10.28 TFLOPS peak, ray-tracing acceleration |
| Memory | 16 GB GDDR6 unified (CPU/GPU shared), 256-bit, 448 GB/s |
| Internal storage | 1 TB custom NVMe SSD, 5.5 GB/s raw read (disc model) |
| Expansion | M.2 PCIe Gen4 x4 NVMe slot (Key M), PS5-compatible drives only |
| Optical | Ultra HD Blu-ray (disc models) |
| USB | Front: USB-C SuperSpeed 10 Gbps + USB-C Hi-Speed; rear: 2x USB-A SuperSpeed 10 Gbps |
| Display | HDMI 2.1 |
| Network | Gigabit Ethernet, Wi-Fi 6 |
| Wireless | Bluetooth 5.1 |
| Audio | Tempest 3D AudioTech (console OS); HDMI audio output |

## Linux driver status (supported firmwares only)

Applies to consoles the loader supports (selected Phat/Slim firmwares
3.00-13.60). It does **not** apply to firmware 14.40; see below.

| Component | Status | Driver / notes |
|---|---|---|
| CPU | Working, boost to 3.5 GHz | Firmware starts at 3.2 GHz; boost via `ps5-cpufreq` kernel driver or `ps5_control` tool |
| GPU | Working, 36 CUs | `amdgpu` + Mesa; 40 CU unlock experimental; dynamic VRAM (512 MB default carve-out) |
| Memory | ~14 GB usable | Firmware retains the remainder; GPU memory comes from the usable pool |
| HDMI video | Working | 1080p/1440p/4K at 60 Hz broadly; 120 Hz and HDR depend on HDMI chip (FLAVA3 vs VERDE) and display; some monitors black-screen at 1440p/4K |
| HDMI audio | Working, with exceptions | AMD/ATI HDMI audio; fails on some monitors per loader bug list |
| HD Audio coprocessor | Unknown | AMD Ariel device; no confirmed Linux support |
| Video decode/encode (VCN) | Working via VAAPI | Decode H.264, HEVC Main/Main 10, VP9, VC-1, MPEG-2; encode H.264, HEVC I-frames only (P-frame chroma corruption) |
| Ethernet | Working | Custom `gbe`/`mts` driver, full gigabit |
| Wi-Fi | Working | Slim: usually MediaTek MT7961 via in-kernel `mt7921e`; some units Marvell IW620 via out-of-tree `mwifiex` port |
| Bluetooth | Working | Internal radio via custom xhci handling; Slim fixes currently in specific images; DualSense works over Bluetooth or USB |
| USB | Working | All ports usable for peripherals; boot from front-bottom Type-C or rear Type-A; USB-C DisplayPort alt-mode experimental, off by default |
| M.2 SSD | Working | Dedicated Linux partition/drive; still needs USB FAT32 boot partition; not on 3.xx firmwares |
| Internal SSD | Untouched | Linux does not write to it |
| Blu-ray drive | Working | Salina AHCI controller, `ahci_salina` driver |
| Fan / boost control | Working | `ps5_control`; enable fan with boost |
| Sleep / standby | Not supported | No resume from rest mode; suspend-to-idle experimental in specific images; screen saver buggy |
| Warm reboot | Experimental | Skips console OS and loader in specific setups |

Known issues from the loader README: screen saver misbehaviour, HDMI
audio and 1440p/2160p output failing on some monitors, VCN HEVC
P-frame chroma corruption, monitor hotswap not renegotiating
resolution automatically.

## Firmware 14.40 status

- The loader supports selected firmwares up to 13.60 and answers
  support for 14.00 and later with "No". Downgrade is not possible.
- No publicly verified hypervisor escape exists for 14.40, so none of
  the driver status above is reachable on 14.40 today.
- The hardware itself is identical to supported Slim units; the
  blocker is firmware-level access, not missing drivers. If loader
  support ever extends to 14.40, the table above is the expected
  starting point, subject to re-verification.
- Preserve firmware 14.40. Do not update, and do not buy an M.2 SSD
  for Linux until support is confirmed in the primary loader repo.

## Sources

- ps5-linux-loader README (primary): https://github.com/ps5-linux/ps5-linux-loader
- PS5 Linux Wiki, Hardware status: https://wiki.ps5-linux.eu/getting-started/hardware/
- Sony PS5 Slim specifications as reproduced from official material
  (CPU/GPU/memory/storage/ports figures above).
