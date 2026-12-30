# CleanMyPS5

One-minute maximum-fan blast for a jailbroken PS5, as a home-screen
app: launch the service payload once, it installs the **CleanMyPS5**
tile (Media tab) and serves the app UI on port 8851. Tap the tile,
press **BLAST FAN 60s**, the fan runs at full speed for 60 seconds
to blow dust out, then the original fan temperature threshold is
restored. The UI shows the countdown, CPU temperature and fan duty.

Keep the service running (add it to Payload Manager autoload) or the
tile page will not load after a reboot. `pkg-source/` holds the same
tile as an installable .pkg (title `CLMP00001`, deeplink to
`http://127.0.0.1:8851/`, 0-byte `eboot.bin`); build with
`pkg-source/build-pkg.sh` (.NET 10 + SvenGDK/LibProsperoPKG, GPL-3.0)
and install via PKG Manager if you prefer that route. The payload
installing the tile itself means the .pkg is optional.

A native sandboxed shell app (PS5CLEAN/Breeze style) is not used:
it could not touch `/dev/icc_fan` itself and would still start this
service via elfldr, so the deeplink tile + privileged service is
the working equivalent.

This is not storage cleaning and not a substitute for cleaning the
console by hand. Loosening dust is the hope, not a proven effect.

## How it works

The payload reads the current fan temperature threshold, sets a 30 C
target (the lowest documented in-range value; the console cannot reach
it, so its own fan driver runs the fan at maximum), re-applies the
target every 2 seconds in case the system resets it, and restores the
original target after 60 seconds. Notifications at start, halfway and
done. A log with timestamps, temperatures and fan duty is written to
`/data/clean-my-ps5/clean.log`.

Safety behaviour:

- If the original target cannot be read back plausibly, it does not
  start — there would be nothing safe to restore to.
- The blast target is never above the original target.
- It aborts and restores if the CPU temperature passes 95 C or the
  temperature sensor fails three reads in a row.
- Restore runs on completion, abort and error paths, and the restored
  value is read back and logged.

Close other fan-control payloads before launching: two tools writing
the threshold will fight each other.

## Fan API sources

Original implementation; no upstream code copied. Documented API facts:

- `/dev/icc_fan`, 28-byte buffer, target Celsius in byte 5;
  GET ioctl `0xC01C8F08`, SET ioctl `0xC01C8F07` — documented by
  phantomptr/ps5upload (`payload/include/fan_servo.h`), used by
  Phynix88/ps5-hass-payload (checked on FW 13.60, factory 91 C; GPL-3.0)
  and owendswang/ps5-fan-control (threshold range 30–90 C, fan duty via
  `sceKernelGetCurrentFanDuty`; GPL-3.0).
- PS5CLEAN pulses a 20 C target for the blast half of its cycle; this
  payload uses 30 C, the lowest value inside the documented range.

Console-verified on PS5 Slim firmware 14.40 (2026-12-30): the
one-shot v0.1.0 blast ran 60 seconds and restored the target. The
v0.2.0 tile + UI service form is not yet console-verified.

## Build

Host tests (no SDK): `make test`

Payload ELF (ps5-payload-dev SDK):
`PS5_PAYLOAD_SDK=/path/to/sdk make`
