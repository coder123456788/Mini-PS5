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
