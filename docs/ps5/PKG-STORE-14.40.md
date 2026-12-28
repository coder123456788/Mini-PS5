# PKG Store on PS5 14.40 — component map

Goal: the **original native Store interface** (`NPXS39041`,
LightningMods Homebrew Store, GPL-3.0) working on firmware 14.40 —
not a replacement UI. The Store app is installed and launches; it
stops at "etaHEN did not give the Store access to the console"
because etaHEN has no 14.40 build.

## Components

| Component | Needs privilege? | State |
|---|---|---|
| Native Store app (original UI) | sandboxed app | Installed, launches, blocked at daemon check |
| Catalog service (browse metadata) | no | **Built**: `homebrew/store-backend/` parses `payload-repo/payloads.json` |
| Download queue (states, progress, dedupe, retry x3) | no | **Built + tested** (mock transport) |
| Download transport + SHA-256 verify | no | **Built**: SceHttp2 streaming download, checksum gate before dispatch; host-tested, not console-verified |
| Install dispatch (Payload Manager :8084, PKG Manager fork :8844) | no (documented local APIs) | **Built + wired**: queue downloads, verifies, then dispatches; fork API is `POST /api/install {"path": local}` (verified in fork source), Payload Manager launch by id (first install still via GET tab) |
| Backend HTTP API (port 8847; moved from 8846, hung old instance holds it) | no | **Console-verified** (status endpoint, 2026-12-28): `GET /api/v2/status` on retail Slim 14.40; `GET /` phone install test page added (buttons POST install; test harness, not native Store UI); `POST /api/v2/install?id=` / `retry` not yet exercised on console |
| Health/diagnostics | no | **Built + tested** |
| Privileged daemon interface (mock) | interface only | **Built + tested**: absent/ready/error |
| etaHEN-equivalent app-jailbreak daemon | **yes — kernel credential patching** | **Unavailable**: not implemented here; etaHEN/Lapy have no 14.40 build |
| Store app fork changes (userland) | no | Not needed yet: unmodified app + daemon is the target |

## Compatibility (14.40)

- Diagnostics payload is console-verified on retail Slim 14.40,
  proving the userland payload surface this backend uses.
- Backend console-verified 2026-12-28 on retail Slim 14.40
  (build `24ffa25`, port 8847): `GET /api/v2/status` returned
  `catalog_items: 3`, `queued: 0`, `daemon_ready: false`,
  `native_store_usable: false`, with items Mini PS5 Diagnostics
  v0.1.0, PKG Manager (Mini PS5 fork) v1.5.1-mini1 and Mini PS5
  Store v0.2.0 all `available` (progress/attempts/bytes 0, no
  error). `pkgmgr.elf` was also seen running in Payload
  Manager's Active Processes. Scope: status endpoint only —
  SceHttp2 download, checksum gate and install dispatch are
  still host-tested only; native Store remains blocked on the
  unavailable daemon, exactly as the health fields report.
- Backend payload uses only sockets + notifications: no offsets,
  no kernel access, firmware-agnostic.
- Single missing dependency is the privileged daemon, treated as
  injected interface (`sb_daemon_iface`) with a mock, so everything
  else is developed/tested now and integrates unchanged if/when a
  14.40 daemon exists.

## Build / test

```sh
make -C homebrew/store-backend test
PS5_PAYLOAD_SDK=/path/to/sdk make -C homebrew/store-backend payload
```

## Next

1. ~~Console-verify backend status JSON~~ done 2026-12-28.
   Remaining: one `.elf` install (SceHttp2 download + checksum +
   launch dispatch), then one `.pkg` install through the PKG
   Manager fork.
2. Add the backend to the payload-repo catalog once its ELF is
   uploaded, so it installs from the GET tab like the others.
3. When a 14.40 daemon exists: implement `sb_daemon_iface` against
   its documented IPC, health flips to `native_store_usable=true`,
   open the unmodified native Store.
