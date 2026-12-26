# Userspace rehearsal plan (VM + Mini PS4)

Plan document for issue #7 (M2). Written 2026-12-26.

> **This is a rehearsal, not a PS5 boot.** Nothing here runs on, or
> proves anything about booting, the PS5 Slim on firmware 14.40.
> Linux boot on 14.40 is currently unsupported upstream; see
> `docs/TRIGGER-WATCH.md`. The point of this plan is to have a
> known-good Arch userspace, package set, desktop configuration
> and test routine ready *before* any trigger fires, rehearsed on
> hardware we already control: a generic x86_64 VM and Mini PS4
> (Arch Linux on PS4, KDE Plasma, already boot-proven).

Issue #7 acceptance is **not** met by this plan: it requires a
boot log + package list committed and the framework running in
that userspace. This document is the plan to get there; the issue
stays open until the rehearsal is actually run and its artefacts
committed.

## Goals

1. Define one Arch-based userspace profile (packages, services,
   desktop) that is identical in intent across VM and Mini PS4,
   with hardware-specific parts isolated behind an abstraction.
2. Prove the Mini PS5 framework (`homebrew/starter/`) builds,
   tests and runs in that userspace on both targets.
3. Produce committable evidence: boot log, package list, test
   output, and a filled-in checklist per target.
4. Keep every PS5-specific assumption labelled as such, so nothing
   rehearsed here is later mistaken for measured PS5 behaviour.

## Targets

| Target | Role | Known constraints |
| --- | --- | --- |
| x86_64 VM (QEMU/KVM or VirtualBox) | Clean-room reference: fresh Arch install, no console quirks | Virtual GPU (virtio-gpu/qxl), virtual NIC/disk; performance numbers meaningless |
| Mini PS4 (Arch, KDE Plasma 1920x1080@60) | Real console-class AMD APU Linux, existing daily system | Custom `mesa-ps4` must not be removed/replaced by package operations; known-good boot config must be preserved; LXQt fallback exists |

Rules for Mini PS4 rehearsal: snapshot/backup first, one change at
a time, never let a package transaction replace `mesa-ps4`, and
stop at the first sign the known-good boot is at risk. The
rehearsal must be removable (package list diff recorded) so Mini
PS4 returns to its prior state.

## Userspace profile

### Base system

- Arch Linux x86_64, systemd, `base` + `base-devel` (build tools
  needed for the framework), `linux` kernel in VM (Mini PS4 keeps
  its existing kernel — do not change it for the rehearsal).
- Locale `en_US.UTF-8`, timezone set explicitly, hostname distinct
  per target (`mini-ps5-rehearsal-vm`, existing Mini PS4 hostname
  unchanged).
- One non-root user with sudo; SSH optional in VM only, off by
  default on Mini PS4 (existing policy).

### Package groups

Record exact versions at rehearsal time (`pacman -Q`); the groups
below are intent, not a frozen list.

- **Core CLI:** `git`, `curl`, `wget`, `htop`, `fastfetch` (or
  equivalent), `usbutils`, `pciutils`, `lm_sensors`, `nvme-cli`,
  `smartmontools`, `bluez`, `bluez-utils`, `networkmanager`.
- **Build:** `gcc`, `make`, `cmake`, `pkgconf`, `python`,
  `python-pip` (only if a test needs it).
- **Graphics/desktop:** `mesa` (VM only — Mini PS4 keeps
  `mesa-ps4`), `vulkan-icd-loader`, `libva`, `libva-utils`
  (`vainfo`), `mesa-utils` (`glxinfo`/`eglinfo`).
- **KDE Plasma:** `plasma-desktop`, `plasma-workspace`, `sddm`
  (VM; Mini PS4 keeps its existing display-manager setup),
  `konsole`, `dolphin`, `kate`, `ark`, `spectacle`,
  `plasma-nm`, `bluedevil`, `powerdevil`, `kscreen`.
  Wayland session preferred; X11 session as fallback check.
- **Audio:** `pipewire`, `pipewire-pulse`, `wireplumber`,
  `alsa-utils`.
- **Fonts:** `noto-fonts`, `noto-fonts-emoji`,
  `ttf-dejavu` (minimum legible set; expand later).

Deliberately excluded for now: Steam/games, AUR helpers and AUR
packages (keep the profile reproducible from official repos),
anything PS5-specific (no ps5-linux tools — they target supported
firmwares and real PS5 hardware, neither of which this rehearsal
has).

### Services

Enabled: `NetworkManager`, `bluetooth`, `sddm` (VM), `fstrim.timer`.
Disabled/not installed: SSH server (VM may enable for convenience,
documented as VM-only), printing, avahi unless a test needs it.

## Driver / hardware abstraction

The framework and any future Mini PS5 userspace code must not
hard-code target hardware. Rehearsal enforces this split:

- **Platform layer** (per target): reads `/proc` and `/sys` for
  CPU, memory, GPU, storage, network; reports what it finds.
  VM, Mini PS4 and (one day, hypothetically) PS5 backends are
  separate implementations behind one interface.
- **Documented-spec data** (PS5 Slim figures from
  `docs/HARDWARE.md`) stays clearly labelled *documented, not
  measured* and is never mixed into measured reports.
- **Graphics:** code targets Vulkan/OpenGL via Mesa abstractions
  only; no direct DRM/KMS ioctls, no GPU-vendor assumptions.
  VM (virtio-gpu) vs Mini PS4 (`mesa-ps4`, Liverpool GPU) already
  exercises two very different Mesa paths.
- **Input:** keyboard/mouse via libinput/KDE; gamepad via the
  standard evdev/SDL path if tested — no console-specific HID
  assumptions.
- **Storage/network/audio:** standard block devices,
  NetworkManager, PipeWire/ALSA. Any future PS5 quirks (custom
  drivers on supported firmwares) belong in the platform layer,
  not in applications.

If a rehearsal step only works because of a VM or Mini PS4 quirk,
record it as a target quirk in the test notes — do not bake it
into the profile.

## Procedure

### Phase A — VM rehearsal

1. Create VM: 4 vCPU, 8 GiB RAM, 40 GiB disk, virtio disk/NIC,
   virtio-gpu with 3D acceleration if available, UEFI firmware.
2. Install Arch (archinstall or manual; record which and the
   profile/answers used), then apply the package groups and
   services above.
3. Reboot; capture boot log (`journalctl -b --no-pager`) and
   `pacman -Q` package list to files for commit.
4. Build and test the framework from a clean clone:
   `make` + unit tests in `homebrew/starter/`; record output.
5. Run the test checklist below; record pass/fail per item.

### Phase B — Mini PS4 rehearsal

1. Record pre-state: `pacman -Q`, enabled services, and confirm
   known-good boot (KDE Plasma 1920x1080@60) before touching
   anything. Verify `mesa-ps4` present and pinned against
   replacement (check every pacman transaction preview).
2. Install only the missing packages from the profile; record the
   exact transaction. No kernel, bootloader, or `mesa-ps4`
   changes. One variable at a time.
3. Reboot; confirm known-good boot still holds; capture boot log
   and post-state `pacman -Q`.
4. Clean-clone framework build + unit tests; record output.
5. Run the test checklist; record pass/fail and any Mini PS4
   quirks separately from profile defects.
6. Decide keep-or-revert for each added package; if reverting,
   remove exactly the recorded transaction and re-verify boot.

### Phase C — Evidence commit

Commit under `docs/rehearsal/` (created at rehearsal time, not by
this plan): per-target boot log, package list, framework test
output, and the filled checklist, each labelled with target, date
and "rehearsal — not PS5". Then update issue #7 against its
acceptance criteria (boot log + package list committed; framework
runs in that userspace).

## Test checklist (per target)

- [ ] Boots to KDE Plasma login; Wayland session starts
- [ ] Resolution/refresh correct (VM: as configured; Mini PS4:
      1920x1080@60), `kscreen-doctor -o` recorded
- [ ] `glxinfo -B` / `eglinfo` renderer recorded; no llvmpipe
      fallback on Mini PS4 (VM result labelled as virtual GPU)
- [ ] `vulkaninfo --summary` recorded (or absence noted)
- [ ] `vainfo` recorded (or absence noted)
- [ ] Audio: PipeWire running, test tone/output device listed
      (`wpctl status`)
- [ ] Network: NetworkManager connected, DNS + HTTPS fetch works
- [ ] Bluetooth: `bluetoothctl show` works (pairing optional)
- [ ] USB storage: mount/unmount a USB drive, read/write test file
- [ ] Framework: clean clone builds with no warnings-as-errors
      failures; unit tests pass; hardware-info report runs and
      shows *measured* target data only
- [ ] Reboot persistence: second boot reaches desktop unaided
- [ ] Shutdown clean; no filesystem errors on next boot
- [ ] (Mini PS4 only) `mesa-ps4` untouched, known-good boot
      config unchanged, LXQt fallback still available

## What this does not prove

- That Linux can boot on the 14.40 PS5 Slim (it currently cannot,
  per `docs/TRIGGER-WATCH.md`).
- PS5 GPU/storage/network/audio driver behaviour, performance,
  thermals, or usable RAM — all unmeasurable until a real boot
  on supported firmware/hardware exists.
- That this package set is final for Mini PS5; it is a rehearsal
  profile to be revised with evidence.

## Dependencies and blockers

- Issue #7 depends on M1 (Mini PS4 build reproduction); Phase B
  should not start until the framework build is known-good on
  Mini PS4, or Phase B step 4 becomes that reproduction and is
  labelled as such.
- VM host availability (PC at dad's / Mini PS4 itself as host) is
  a scheduling constraint, not a technical blocker.
- No PS5 involvement, no firmware risk: the target console is not
  touched by this plan.
