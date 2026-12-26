# PS4 Linux setup (Mini PS4)

This document records the existing PS4 Linux setup used as the
off-PS5 test host for Mini PS5 development. It describes the current
state of that machine only. It is not a guide to obtaining,
installing, or running any exploit, payload, or homebrew enabler,
and it contains no deployment steps for those.

Status labels used in this document:

- **Verified** — observed on the recorded setup, or recorded from a
  physical test run on it.
- **Hypothesis** — expected or inferred, not yet confirmed by a
  recorded test.
- **Blocker** — a known problem that prevents a step from working.

## Recorded setup

| Item | State | Status |
|---|---|---|
| Console | PS4 Slim CUH-2116A, Belize2 A0 | Verified |
| Firmware | 13.50. Stay on this firmware; do not update. | Verified |
| Homebrew environment | GoldHEN, reached through a browser host. State only; no deployment steps are documented here. | Verified |
| GoldHEN servers | PayLoader server on port 9090 and FTP server on port 2121, both enabled in GoldHEN settings. | Verified |
| Linux loader | Linux Loader, 512 MB variant. | Verified |
| Display | RGB Range set to Limited. | Verified |
| Boot arguments | No active `bootargs.txt`. This is part of the known-good boot configuration; do not add one casually. | Verified |
| Kernel | 7.3.4-Strawberry line. | Verified |
| Userspace | Mini PS4: Arch-based Linux, KDE Plasma desktop at 1920x1080 @ 60 Hz. | Verified |
| Root filesystem image | `linux.img`, 250 GiB, on internal storage. | Verified |
| Fallback image | `linux-old.img` retained as a fallback. Keep it until the current image has a track record of normal boots; deleting it is a separate, deliberate decision. | Verified |
| Host CPU as measured under Linux | AMD LVP2C-A0, 8 logical processors, 6922 MB RAM total (recorded physical test, 2026-12-26). | Verified |

Notes:

- The PS4 host figures above are **host-measured** values from Linux
  running on the PS4. They are not PS5 data. The PS5 figures in this
  repository are documented specifications, labelled
  `documented-not-measured`; the two must never be conflated.
- Firmware preservation applies to both consoles in this project:
  the PS4 stays on 13.50 and the PS5 research target stays on
  14.40. Updating either is out of scope without exact
  device-and-build evidence and an explicit decision.

## Networking notes

The GoldHEN servers (PayLoader 9090, FTP 2121) are local-network
services. They need the console to have an IP address on the local
network; they do not need internet access.

- The console address is assigned by DHCP, so it can change between
  sessions. **Check the console's current IP address before
  connecting over FTP** (or to the PayLoader server) instead of
  reusing an address from a previous session. Status: Verified.
- A connection test result of "Obtain IP Address: Successful"
  together with "Internet Connection: Failed" is **expected** when
  update-blocking DNS is configured, and it is sufficient for the
  local servers. The failed internet check is not, by itself, a
  fault to fix. Status: Verified.

## Troubleshooting

| Symptom | Cause | Fix | Status |
|---|---|---|---|
| `PayLoader failed to get IP. Aborting...` | The network connection method is set to LAN Cable while no cable is connected, so the console has no IP address for the server to bind to. | Set up a Wi-Fi connection instead: manual DNS using update-blocking DNS servers, MTU set to Automatic, Proxy Server set to Do Not Use. Then confirm the connection test shows "Obtain IP Address: Successful"; "Internet Connection: Failed" is expected with blocking DNS (see above). | Verified |
| FTP or PayLoader connection refused / times out at a previously working address | DHCP assigned a different address this session. | Check the console's current IP address and connect to that address (FTP port 2121, PayLoader port 9090). Confirm both servers are still enabled in GoldHEN settings. | Verified |
| Linux fails to boot after a configuration change | An active `bootargs.txt` was introduced, or the loader variant / RGB range was changed away from the known-good pair (512 MB loader, RGB Range Limited, no active `bootargs.txt`). | Restore the known-good configuration above before changing anything else. Change one variable at a time. | Hypothesis |
| Current `linux.img` will not boot | Root filesystem image problem. | Boot the retained `linux-old.img` fallback to recover access, then diagnose. Do not delete the fallback while it is the only known-good image. | Hypothesis |

## Known blockers

- **Blocker:** none recorded for using this machine as a Linux test
  host. It is a development and testing environment for portable
  code; it says nothing about Linux support on the PS5, which
  remains unsupported on firmware 14.40 (see the repository
  README).
