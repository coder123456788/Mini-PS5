# Userspace rehearsal results — issue #7, Lane 1 (VM part)

Run 2026-12-26 in the Muse VM (x86_64). Plan:
`docs/USERSPACE-REHEARSAL.md`. This is a rehearsal, not a PS5
boot: nothing here ran on, or proves anything about, the PS5 Slim
on firmware 14.40 (Linux boot on 14.40 is unsupported upstream;
loader supports selected firmwares ≤13.60, hypervisor patched
~14.00/14.10 — preserve 14.40, do not update).

**Verdict: minimal VM rehearsal VERIFIED; issue #7 acceptance NOT
yet met.** The framework builds, tests and runs inside an isolated
minimal rootfs in this VM. Still missing for #7: a real Arch
userspace boot log + `pacman -Q` package list (Phase A as planned,
or Phase B on Mini PS4), and the framework run on Mini PS4
physical hardware. Exact commands for that are at the end.

Labels below: **verified** = ran here, output captured;
**blocker** = could not run here, reason given; **hypothesis** =
expected but unmeasured.

## Source state (verified)

- Clone `~/workspace/mini-ps5-work`, branch `main`,
  HEAD `d7b7cf370f6d9d97b75fbe0986c8ce2f753004e3`.
- **Blocker / discrepancy:** the task named head `7b914ab`; that
  object is not present in this clone
  (`git cat-file -t 7b914ab` → `fatal: Not a valid object name`).
  No fetch was done (other lanes have uncommitted work in this
  tree). Results below are for `d7b7cf3`.
- To avoid other lanes' uncommitted changes, the build used a
  clean export of HEAD, not the working tree:
  `git archive HEAD homebrew/starter | tar -x -C /tmp/mini-ps5-rehearsal/src`
- Nothing was pushed; no other lane's files were edited. All
  binaries were built under `/tmp` and deleted after capture.

## Environment inventory (verified)

Host: Ubuntu 24.04.5 LTS, kernel `7.0.0-58-generic`, x86_64,
4 logical CPUs (AMD EPYC 9D25), 7997 MB RAM total as measured by
the framework itself. This is a container-like VM, not a clean
Arch install and not QEMU.

| Tool | Present? |
| --- | --- |
| busybox | no |
| docker | no |
| podman | no |
| qemu-system-x86_64 | no |
| pacman | no |
| unshare (util-linux 2.39.3) | yes |
| bwrap (bubblewrap 0.9.0) | yes |
| chroot (coreutils 9.4) | yes |
| gcc 13.3.0, libc6/libc6-dev 2.39-0ubuntu8.12 | yes |

Host packages used (dpkg, this VM only — not an Arch package list):
`gcc 4:13.2.0-7ubuntu1`, `libc6 2.39-0ubuntu8.12`,
`libc6-dev 2.39-0ubuntu8.12`, `util-linux 2.39.3-9ubuntu6.6`,
`bubblewrap 0.9.0-1ubuntu0.3`, `coreutils 9.4-3ubuntu6.3`.

**Blocker:** no Arch, no systemd session, no KDE, no GPU stack in
this VM, so Phase A checklist items for desktop/GPU/audio/
Bluetooth/USB and the `journalctl -b` boot log cannot be produced
here. They are not faked below; they belong to the Mini PS4 run.

## Build + tests (verified)

```sh
cd /tmp/mini-ps5-rehearsal/src/homebrew/starter
make test
```

```
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_app tests/test_app.c src/app.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_framework tests/test_framework.c src/app.c src/log.c src/config.c src/input.c src/fb.c src/platform.c src/hwinfo.c
cc -std=c11 -Wall -Wextra -Werror -O2 -o test_platform tests/test_platform.c src/platform.c src/hwinfo.c
./test_app        -> all tests passed
./test_framework  -> framework tests passed
./test_platform   -> platform tests passed
exit=0
```

Static build for the rehearsal rootfs (no shared libs to copy):

```sh
make clean
make CFLAGS="-std=c11 -Wall -Wextra -Werror -O2 -static"
file mini-ps5-starter
# ELF 64-bit LSB executable, x86-64, statically linked, not stripped
ldd mini-ps5-starter
# not a dynamic executable
# size 810744 bytes
# sha256 7279881760c2f8623e4fc70dd46f8f05a1f27be807540e97b15115b067b2e647
```

Host run (baseline, before isolation): exit 0,
`framebuffer: 320x180 checksum=ffddcc49`, measured host report
(Ubuntu 24.04, AMD EPYC 9D25, 4 logical, 7997 MB) kept separate
from the documented PS5 Slim spec report
(`source: documented-not-measured`).

## Rehearsal rootfs (verified)

Minimal root, built by hand — one static binary, one config, one
labelled `os-release`. No packages inside it; that is the point of
the static build.

```sh
R=/tmp/mini-ps5-rehearsal/rootfs
mkdir -p $R/bin $R/etc $R/proc $R/sys $R/dev $R/tmp $R/home/rehearsal
cp mini-ps5-starter $R/bin/
printf 'width=320\nheight=180\nvsync=true\ntitle=Mini PS5 rehearsal\n' > $R/etc/mini-ps5.cfg
printf 'PRETTY_NAME="Mini PS5 userspace rehearsal (VM, not PS5)"\nNAME="rehearsal-rootfs"\nID=rehearsal\nVERSION_ID="7"\n' > $R/etc/os-release
```

File list (`find $R -type f`, total 804K):

```
bin/mini-ps5-starter  810744 bytes  sha256 72798817…e647 (above)
etc/mini-ps5.cfg          57 bytes  sha256 32d83345efcfd854d91a917f1a446b4c13ef8ddbff36a9394535b32c92b7d85b
etc/os-release           109 bytes  sha256 e24f7dae54321b0f76d7d4b479fdf9525990560519d482326a804611135770ea
tmp/boot.log              31 bytes  (written by the run, see below)
```

## Isolated runs

### Attempt 1 — plain chroot (verified, exit 0)

```sh
chroot $R /bin/mini-ps5-starter /etc/mini-ps5.cfg /tmp/boot.log
```

Ran; config read from inside the rootfs
(`config: 320x180 vsync=on title=Mini PS5 rehearsal`,
`[INFO] config: 4 entries`), checksum `ffddcc49`,
`host_os: rehearsal-rootfs`. With no `/proc` mounted the measured
report honestly degraded: `host_cpu: unknown`,
`host_ram_available_mb: unknown` (total RAM still measured via
sysconf: 7997 MB). Log file written inside the rootfs:
`tmp/boot.log` → `[INFO] framework demo complete`.

### Attempt 2 — unshare namespaces + chroot (verified, exit 0; proc mount blocked)

```sh
unshare --user --map-root-user --mount --pid --fork --uts --net sh -c "
  mount -t proc proc $R/proc
  mount -t tmpfs tmpfs $R/tmp
  chroot $R /bin/mini-ps5-starter /etc/mini-ps5.cfg /tmp/boot.log"
```

- `mount -t proc` → `permission denied` (**blocker**: this VM's
  container policy forbids a fresh proc mount, even in a user
  namespace).
- tmpfs mount OK; binary ran in user+mount+pid+uts+net namespaces
  with no network, exit 0, checksum `ffddcc49`, same honest
  `unknown` CPU fields as attempt 1.

### Attempt 3 — bwrap (blocker, exit 1)

```sh
bwrap --ro-bind $R / --proc /proc --dev /dev --tmpfs /tmp \
  --unshare-all --hostname mini-ps5-rehearsal-vm \
  /bin/mini-ps5-starter /etc/mini-ps5.cfg /tmp/boot.log
# bwrap: Can't mount proc on /newroot/proc: Operation not permitted
```

Same proc-mount policy as attempt 2. Not retried with sudo tricks.

### Attempt 4 — unshare + bind-mounted /proc files (verified, exit 0)

Workaround for the proc-mount blocker: bind the two files the
framework reads, instead of mounting procfs.

```sh
touch $R/proc/cpuinfo $R/proc/meminfo
unshare --user --map-root-user --mount --pid --fork --net sh -c "
  mount --bind /proc/cpuinfo $R/proc/cpuinfo
  mount --bind /proc/meminfo $R/proc/meminfo
  chroot $R /bin/mini-ps5-starter /etc/mini-ps5.cfg /tmp/boot.log"
```

Full captured log:

```
cpuinfo bind ok
meminfo bind ok
[INFO] config: 4 entries (file /etc/mini-ps5.cfg, defaults if missing)
[INFO] framework demo complete
Hello from PS5 research starter (running on linux, off-console prototype)
target firmware 14.40: yes
config: 320x180 vsync=on title=Mini PS5 rehearsal
input: confirm pressed=yes axis_x=0.37
framebuffer: 320x180 checksum=ffddcc49
host platform: linux, firmware query: unknown (stub)
host hardware report (measured on this PC):
host_os: rehearsal-rootfs
host_os_version: 7 (kernel 7.0.0-58-generic)
host_arch: x86_64
host_cpu: AMD EPYC 9D25 126-Core Processor
host_cpu_logical: 4
host_ram_total_mb: 7997
host_ram_available_mb: 256
source: host-measured (this PC, not a PS5)
PS5 hardware report (documented spec):
model: PS5 Slim (documented spec, not measured)
cpu: AMD Oberon, 8c/16t Zen 2 up to 3.5 GHz
gpu: RDNA 2, 36 CU up to 2.23 GHz
ram_mb: 16384
storage_gb: 1000
firmware: 14.40
source: documented-not-measured
inner-exit=0
```

Note: bind-mounted `/proc/cpuinfo`+`meminfo` are live views of
this VM's kernel data, but the rootfs `os-release` is the
rehearsal label — so `host_os: rehearsal-rootfs` with a real
measured CPU/RAM is exactly the measured-vs-labelled split the
rehearsal is meant to prove. Kernel version comes from `uname(2)`
and is this VM's kernel, not a rehearsal kernel.

## Checklist mapping (from USERSPACE-REHEARSAL.md)

Verified in this VM:

- [x] Framework: clean export builds with `-Wall -Wextra -Werror`,
      unit tests pass, hardware-info report runs and shows
      measured target data only, documented PS5 spec separate.
- [x] Framework runs in an isolated userspace (chroot and
      user/mount/pid/net namespaces), config-from-disk and
      rotating file log work inside the rootfs.
- [x] Checksum stable across host/chroot/namespace runs:
      `ffddcc49`.

Blockers in this VM (not attempted, not faked):

- [ ] Boots to KDE Plasma / Wayland, resolution, `kscreen-doctor`
- [ ] `glxinfo`/`eglinfo`, `vulkaninfo`, `vainfo`
- [ ] Audio (PipeWire/`wpctl`), Bluetooth, USB storage
- [ ] NetworkManager/DNS/HTTPS (namespace run had no network by
      design; host networking was not rehearsed)
- [ ] Arch boot log (`journalctl -b`) and `pacman -Q` package list
- [ ] Reboot persistence / clean shutdown of a rehearsal system

Hypothesis (unmeasured): the same static binary will run
unchanged on Mini PS4 (x86_64 Arch, glibc) and report
`host_class`-style measured PS4 data there; the earlier physical
Mini PS4 run already verified host reporting on that hardware,
but this exact rootfs/binary has not been run there.

## Finish #7 on Mini PS4 — exact commands for the Mini PS4 owner

Run on Mini PS4 (Arch, KDE Plasma 1920x1080@60) in Konsole.
Rules from the plan: known-good boot first, one change at a time,
never let a package transaction replace `mesa-ps4`, no kernel or
bootloader changes, no `bootargs.txt`. This sequence installs
nothing; it only records state, builds in your home folder, and
writes evidence files you can send back / commit under
`docs/rehearsal/`. If anything fails, run the grep line at the end
and send its output.

```sh
# 1. Pre-state (record before touching anything)
mkdir -p ~/rehearsal7 && cd ~/rehearsal7
pacman -Q > pacman-before.txt
pacman -Q mesa-ps4
systemctl --failed
kscreen-doctor -o > kscreen.txt 2>&1; cat kscreen.txt

# 2. Boot log + package list (the #7 artefacts)
journalctl -b --no-pager > boot-log.txt
pacman -Q > package-list.txt
wc -l boot-log.txt package-list.txt

# 3. Graphics / audio / network evidence (absence is fine, record it)
glxinfo -B > glxinfo.txt 2>&1; head -5 glxinfo.txt
vulkaninfo --summary > vulkaninfo.txt 2>&1; head -5 vulkaninfo.txt
vainfo > vainfo.txt 2>&1; head -5 vainfo.txt
wpctl status > wpctl.txt 2>&1; head -5 wpctl.txt
bluetoothctl show > bluetooth.txt 2>&1; head -5 bluetooth.txt
nmcli -t -f STATE,CONNECTIVITY general

# 4. Framework: clean clone, build, test, run
cd ~/rehearsal7
git clone https://github.com/coder123456788/Mini-PS5.git
cd Mini-PS5/homebrew/starter
make test 2>&1 | tee ~/rehearsal7/make-test.txt
make 2>&1 | tee ~/rehearsal7/make.txt
./mini-ps5-starter 2>&1 | tee ~/rehearsal7/run.txt
grep checksum ~/rehearsal7/run.txt
```

Expected: all three test suites pass, `checksum=ffddcc49`, and the
measured host report shows Mini PS4's real CPU/RAM/OS (not a PS5),
with the documented PS5 spec printed separately. Then reboot once
normally, confirm KDE still comes up at 1920x1080@60, and send
back the `~/rehearsal7/*.txt` files (or commit them under
`docs/rehearsal/` labelled "Mini PS4 rehearsal — not PS5") to
close #7.

If a step fails, send this output:

```sh
grep -iE 'error|fail|denied|not found' ~/rehearsal7/*.txt
```

Do not install the plan's package groups as part of this run; if
a tool above is missing (e.g. `vulkaninfo`), record the
"command not found" in its `.txt` and stop there — installing is
a separate, one-variable-at-a-time decision with the pacman
preview checked for `mesa-ps4` replacement.

## What this does not prove

- Linux boot on the 14.40 PS5 Slim (unsupported; preserve
  firmware, no update).
- PS5 GPU/storage/network/audio behaviour, performance, thermals
  or usable RAM.
- That the rehearsal package profile is final, or that KDE/GPU/
  audio work in the rehearsal userspace — those are Mini PS4
  Phase B items above.
