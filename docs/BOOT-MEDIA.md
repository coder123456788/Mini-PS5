# Boot Media and Root Filesystem Layout

Status as of 26 December 2026. Primary sources only: the `ps5-linux`
project repositories and PlayStation's official M.2 support page.
This document describes storage layout and requirements on firmwares
the project supports. It contains no exploitation procedure.

## Verdict for this console

**Blocked on 14.40, and nothing below is a reason to buy anything.**
The loader supports selected firmwares up to 13.60, answers support
for 14.00+ with "No," and downgrading is impossible. [1] Storage
preparation cannot change that. The purchase list at the end is
marked **do-not-buy until the M3 trigger**: a primary source listing
14.40 on Slim as supported (see `docs/BOOT-CHAIN.md`). Until then,
this document is a record of what would be needed, not a shopping
list. In particular, do not update the console firmware to satisfy
any storage requirement below — Sony's "latest system software"
advice for M.2 installation [5] must not be followed for this
project, because updating moves the console further from any future
support window and cannot be undone. [1]

## Layout at a glance (supported firmwares)

Linux boot is a per-boot soft-mod, not dual-boot and not an installed
bootloader; the internal SSD and PS5 OS are not modified. [1] Two
storage roles exist:

| Role | Medium | Filesystem | Required? |
|---|---|---|---|
| Boot partition | USB drive | FAT32, label `boot` | Always, even with M.2 rootfs [1] |
| Root filesystem | Same USB drive, or M.2 SSD | ext4, label = distro name | One of the two |

## USB boot drive (required)

Verified requirements from the loader project [1]:

- Minimum 64 GB; an external SSD is strongly recommended over a
  flash drive. The same minimum is repeated in the flashing section.
- Supported boot ports: front bottom Type-C and rear Type-A ports.
  The front top Type-A port is USB 2.0, slower, and not recommended
  for booting. All USB ports remain usable for peripherals once
  Linux is running.
- USB keyboard and mouse are required (dongles supported).
- Optional: USB WLAN adapter; Bluetooth dongle for DualSense (a
  fallback — internal Bluetooth also works, see
  `docs/KERNEL-DRIVERS.md`).

### Partition layout of the shipped image

From the image builder (`ps5-linux-image`) [3][4]:

- GPT disk image. Default single-distro image size is 12,000 MB
  (`--img-size`); the multi-distro image is 32,000 MB. The image is
  written whole to the USB drive, so the drive must be at least the
  image size — but the project's own minimum for the drive is 64 GB,
  which is the number to plan around, not 12 GB. [1][3]
- Single-distro layout: partition 1 is the ext4 root filesystem
  (label = distro name, e.g. `ubuntu2604`) spanning from 500 MiB to
  the end of the image; partition 2 is a FAT32 boot partition from
  1 MiB to 500 MiB (default `BOOT_PART_SIZE=500`), marked ESP,
  label `boot`. A first-boot `grow-rootfs` service expands the
  rootfs to fill the actual drive. [4]
- Multi-distro layout differs in numbering: p1 FAT32 `boot` (shared
  kernel, per-distro initrds, kexec scripts), then one ext4 rootfs
  partition per distro. [3]
- The FAT32 partition holds the kernel (`bzImage`), `initrd.img`,
  `cmdline.txt` (kernel command line, including
  `root=LABEL=<distro>`) and `vram.txt` (VRAM size, default
  `0x20000000` = 512 MB). It is mounted at `/boot/efi` in the
  running system. [1][3][4]
- Pre-built images are published by the image project; the loader
  README recommends the Ubuntu 26.04 image. Building an image
  instead needs Docker and ~30 GB free disk space on the build
  machine. [1][3]

## M.2 SSD rootfs (optional, supported firmwares ≥4.00)

Verified from the loader project [1]:

- On supported firmwares from 4.00 onward, an M.2 SSD can hold the
  Linux installation. It is then **exclusive to Linux** and cannot
  be used for PS5 game storage at the same time. A drive previously
  used for games must be reformatted in PS5 OS first.
- Firmware 3.xx has no M.2 support in the loader (the console fails
  to boot with one attached).
- Even with the rootfs on M.2, the USB drive with the FAT32 boot
  partition is still required; only the USB ext4 partition becomes
  reusable. Booting from M.2 is selected by changing the `root=`
  label in `cmdline.txt` (e.g. `root=LABEL=ubuntu2604-m2`).

The drive itself must meet Sony's PS5 expansion requirements [5]:

| Requirement | Sony specification |
|---|---|
| Interface | PCIe Gen4x4 M.2 NVMe SSD, Socket 3 (Key M) |
| Capacity | 250 GB – 8 TB |
| Form factor | 2230, 2242, 2260, 2280, 22110 |
| Size incl. cooling | Width ≤25 mm; length 30/42/60/80/110 mm; thickness ≤11.25 mm (≤8.0 mm above board, ≤2.45 mm below) |
| Sequential read | 5,500 MB/s or faster recommended |
| Cooling | Effective heat dissipation required (heatsink / heat-transfer sheet, built-in or attached); do not run without it; do not add a second heatsink over a built-in one |

Also from Sony: M.2 SATA SSDs are not supported; Host Memory Buffer
is not supported by the console (HMB-dependent drives may run slower
than expected); single- and double-sided devices are supported; SIE
does not guarantee every spec-meeting drive works. [5] Note Sony's
page also says to install the latest system software first — for
this project that instruction is explicitly **not** to be followed
(see verdict above).

## Rootfs options compared

| Option | Verified properties | Trade-off |
|---|---|---|
| USB ext4 rootfs | Default; image written to ≥64 GB USB drive, rootfs grows to fill it [1][4] | Simplest; speed bounded by USB drive/port; use front-bottom Type-C or rear Type-A [1] |
| M.2 ext4 rootfs | Dedicated Linux drive, ≥4.00 supported firmwares; USB FAT32 still required [1] | Fastest storage; drive lost to PS5 game storage; extra purchase; Sony size/cooling rules apply [5] |
| Multi-distro USB | 32 GB image, shared FAT32 boot + per-distro ext4 rootfs, kexec switching [3] | More space and complexity; still needs the ≥64 GB drive [1] |

Unknown: sustained USB rootfs performance figures, USB drive model
compatibility, and whether any specific M.2 model is trouble-free
under Linux on PS5 are not documented in the primary sources checked.
Sony's 5,500 MB/s figure is a recommendation for PS5 game storage,
not a measured Linux requirement. [5]

## What NOT to buy yet (14.40)

**Do-not-buy until the M3 trigger** (a primary source lists 14.40
Slim as supported). None of these purchases moves 14.40 closer to
booting Linux:

- **M.2 SSD (any)** — the largest, least reversible spend; exclusive
  to Linux once used that way, and unusable for this project while
  14.40 is unsupported. Also do not buy a heatsink for one.
- **External USB SSD / 64 GB+ USB drive bought for this project** —
  required eventually on supported firmwares, but pointless to buy
  now; if a suitable drive is already owned, no action is needed
  either way.
- **USB WLAN adapter, Bluetooth dongle, spare keyboard/mouse** —
  optional/fallback items even on supported firmwares. [1]
- **Anything justified by "preparing the image"** — images and
  kernel versions move with the project (see
  `docs/KERNEL-DRIVERS.md`); a drive flashed today would likely be
  reflashed if support ever arrived.

What is worth doing now costs nothing: keep the console on 14.40
with automatic updates off, and re-check the loader's supported
firmware list before any purchase. [1]

## Sources

Checked 26 December 2026.

1. ps5-linux/ps5-linux-loader README (commit
   `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`):
   https://github.com/ps5-linux/ps5-linux-loader
2. ps5-linux/ps5-linux-patches README (commit
   `ec8fd5ca7af92346b32c7c92173c47385d9dc66c`):
   https://github.com/ps5-linux/ps5-linux-patches
3. ps5-linux/ps5-linux-image README (commit
   `2a1b22ada418ed1d1a1e27f352106be4b83c25ff`):
   https://github.com/ps5-linux/ps5-linux-image
4. ps5-linux/ps5-linux-image `docker/image-builder/entrypoint.sh`
   and `boot/cmdline.txt` / `boot/vram.txt` at the same commit.
5. PlayStation support, "How to add an M.2 SSD to a PS5 console":
   https://www.playstation.com/en-ca/support/hardware/ps5-install-m2-ssd
