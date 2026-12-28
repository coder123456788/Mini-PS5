# Keyboard & mouse everywhere on PS5 14.40

Goal: USB K&M controls home screen and every app/game, as a DualSense.

## Verdict
Feasible, and largely already built by others. Not yet proven on 14.40.
Our own mapping core is built+tested; virtual-pad injection is the
remaining engineering, not a security boundary.

## Existing route (try first)
- **PS5 Control Hub** (coru182, GPL-3.0): USB K&M / Xbox pad / wheel ->
  virtual DualSense, per-game profiles, PS5 menu profile, settings page
  on port 8099, F11 in-game, Windows key = PS button.
  Needs elfldr + kstuff (both running on Andrei's Slim 14.40);
  ShadowMountPlus only for home-screen icon, otherwise send the ELF to
  elfldr. DualSense must be turned off or games listen to it instead.
  Firmware: developed 11.60, tested 5.02/10.60, **14.00-14.42 claimed
  supported from v0.28, not tested yet** — Andrei would be first 14.40
  tester. Diag ELF first: read-only, logs, no virtual pad, quits 5 min.
  https://github.com/coru182/PS5-Control-Hub
- **Ghostcontrol** (srbraboo): virtual DualSense foundation Control Hub
  builds on: scePadVirtualDeviceAddDevice(type=3), handle via klog
  DEVICE_ADDED, bind to foreground user via ShellUI MBus IPC, feed
  ScePadData via scePadVirtualDeviceInsertData at 60-125Hz.
- **AniketosHEN KBM**: agent injected into each game, overlays pad reads;
  needs its daemon/HEN stack, no 14.40 build known. Not our route.
- Native: some games support K&M themselves; ShellUI does not generally.
- Remote Play: PC K&M is not a system-wide pad route; Control Hub's
  network /play page covers PC K&M over LAN instead (untested upstream).

## Our prototype (homebrew/km-pad/)
- Portable C11 mapping core, host-tested: WASD->left stick (diagonal
  normalised), mouse velocity->right stick with decay, LMB/RMB->R2/L2,
  Space/Ctrl/E/R/Q/F/Shift/arrows/Win/Esc/Tab/wheel/side-buttons->pad.
- Payload skeleton builds with pinned SDK (111,248 B,
  sha256 32a21a85...dc5d), not console-verified; it only notifies.
- SDK facts (pinned pkgmgr-sdk): libScePad exports
  scePadVirtualDevice{AddDevice,DeleteDevice,InsertData,...};
  libSceKeyboard present; no libSceMouse stub (system module resolved
  at runtime in prior art; raw USB HID via libSceUsbd is alternative).

## Blocked / remaining, exactly
1. Injection seam: virtual device handle acquisition + ShellUI MBus
   user binding + 60Hz InsertData loop. Documented in Ghostcontrol;
   needs console iteration, not blind reimplementation.
2. HID seam: keyboard via libSceKeyboard, mouse via runtime-resolved
   libSceMouse or raw USB HID; focus rules (only foreground process
   receives K&M) must be measured on 14.40.
3. Whether Control Hub v0.28+ actually works on 14.40: untested
   upstream. Diag ELF is the safe first test.
No exploit/credential patching involved; this rides on the already
running elfldr/kstuff session like our other payloads.
