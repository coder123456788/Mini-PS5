# Mini PS5 Store

Homebrew store payload for PS5 Slim firmware 14.40. Browse Mini PS5
payloads, see install state, launch and update them from a web UI on
port 8845. Legal homebrew only.

## Why not fork the LightningMods Store app?

The Store app (`Store-R2-PS5.pkg`, title `NPXS39041`) is open source
under GPL-3.0 (LightningMods/PS4-Store), so forking is allowed. The
blocker is architectural, not licensing: as a sandboxed PS5 app it
must ask etaHEN's app-jailbreak daemon to unsandbox it (allowlisted
title IDs include `NPXS39041`), and etaHEN has no 14.40 build. That
is the "etaHEN did not give the Store access to the console" error.

A payload process is already privileged, so this store runs as a
payload instead of an app. It proxies install-state, update and
launch to Payload Manager's local API (`127.0.0.1:8084`, API level 1,
itsPLK/ps5-payload-manager >= 0.6.5). Payload Manager's API cannot
install a payload that is not installed yet, so first-time installs
use Payload Manager's GET tab with the Mini PS5 Payloads source;
after that, this store launches and updates them.

## Build

```sh
PS5_PAYLOAD_SDK=/path/to/sdk LLVM_CONFIG=/usr/lib/llvm-18/bin/llvm-config make
```

## Use

Install from the Mini PS5 Payloads source in Payload Manager, launch
it, then open `http://<console-ip>:8845/` on a phone or PC.

## Home-screen tile and .pkg

On startup the payload installs its own tile: it writes
`/user/app/MPST00001/sce_sys/param.json` + `icon0.png` and registers
the title with `sceAppInstUtil` (the same deeplink shortcut mechanism
Payload Manager and PKG Manager use). The tile appears in the Media
tab as **Mini PS5 Store** and opens `http://127.0.0.1:8845/` in the
console browser. The store payload must be running (autoload it) for
the page to load.

`pkg-source/` is the same tile as an installable package source tree
(title `MPST00001`, content `IV9999-MPST00001_00-MINIPS5STORE0001`,
`applicationCategoryType` 65536, `deeplinkUri` to port 8845, 0-byte
`eboot.bin` — no code runs, so no etaHEN/app-jailbreak is needed).
Build it with `pkg-source/build-pkg.sh` (.NET 10 +
SvenGDK/LibProsperoPKG, GPL-3.0), then install the `.pkg` with PKG
Manager. A native sandboxed store app is not possible on 14.40
without etaHEN's app-jailbreak daemon; the deeplink tile plus the
privileged payload backend is the working equivalent.

Built 2026-12-28 with LibProsperoPKG: `IV9999-MPST00001_00-MINIPS5STORE0001-A0100-V0100.pkg`,
1,062,030 bytes, SHA-256
`ad1c92d25e900e86266e8c819bdddc6b6ea7af6136b060fdc7e7fd6115512b39`
(3 files in image: `eboot.bin`, `sce_sys/param.json`, `sce_sys/icon0.png`;
not console-verified yet). The `.pkg` itself is not committed (binary);
install it via PKG Manager, keep the store payload running/autoloaded.
