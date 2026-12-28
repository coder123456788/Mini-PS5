# Mini PS5 Store backend

Userland backend for native Store integration on 14.40.
See `docs/ps5/PKG-STORE-14.40.md` for the component map.

- `store_backend.{c,h}` — portable C11 core: catalog parse,
  download queue with retry (max 3 attempts), streaming SHA-256
  verification against the catalog checksum, install dispatch,
  mock + detect-only probe (IPC 9028) privileged-daemon interface, health report, status JSON.
  No privileged operations.
- Queue runner `sb_run_job`: download (injected transport) ->
  verify SHA-256 -> dispatch. `.pkg` items go to the PKG Manager
  fork `POST 127.0.0.1:8844/api/install` with JSON
  `{"path":"<local path>"}` (the fork's real API, verified in its
  source — it takes a local path, not a URL, so the queue
  downloads first). `.elf` items go to Payload Manager
  `POST 127.0.0.1:8084/api/v1/launch?id=<id>`; that API launches
  already-installed payloads, first install still uses its GET
  tab. Failures land in `failed` with a stable error string
  (`download_http_404`, `checksum_mismatch`,
  `pkg_manager_unreachable`, ...) and can be re-queued.
- `payload_main.c` — PS5 payload on port 8847 (moved from 8846, see below):
  `GET /` phone install test page (big Install buttons POSTing
  `/api/v2/install?id=<id>`; test harness only, not the native
  Store interface, page states daemon/native health honestly),
  `GET /api/v2/status`, `POST /api/v2/install?id=<id>`,
  `POST /api/v2/retry?id=<id>` (synchronous). Downloads use
  SceHttp2 (http/https; API shape from the pinned SDK
  `http2_get` sample), streaming to `/data/mini-ps5-store/`
  while hashing. Local dispatch is a plain socket POST.
  Daemon mocked absent (honest health).
- `tests/` — host tests with a mock transport: SHA-256 vectors,
  elf/pkg happy paths, checksum mismatch + retry, HTTP/transport/
  dispatch failures, attempt cap, missing checksum, rejection
  bodies, plus the earlier parse/queue/daemon/health tests.

```sh
make test
PS5_PAYLOAD_SDK=/path/to/sdk make payload
```

Console-verified 2026-12-28 (retail Slim 14.40, build
`24ffa25`): payload launched, bound port 8847, and
`GET /api/v2/status` returned `catalog_items: 3`, `queued: 0`,
`daemon_ready: false`, `native_store_usable: false`, items
Mini PS5 Diagnostics v0.1.0 / PKG Manager (Mini PS5 fork)
v1.5.1-mini1 / Mini PS5 Store v0.2.0 all `available`.
`pkgmgr.elf` was seen running in Active Processes at the same
time. Not yet console-verified: SceHttp2 download, file write
and both install dispatches.

Install page console test 2026-12-28 (build `2d6b0e5`, owner
screenshot): `GET /` on port 8847 renders the catalog with
Install buttons; tapping Install on Mini PS5 Store v0.2.0
**failed** with `state: failed`, `attempts: 1`, `bytes: 0`,
`error: download_transport_error`. Page + POST route work on
console; SceHttp2 download transport does not yet (0 bytes),
so checksum/dispatch were never reached. Next: log the
SceHttp2 error code.

Console test 2026-12-28: port 8846 unavailable, no stage info.
Hardened: catalog/queue/buffers static (were ~60KB on the payload
main stack), SIGPIPE ignored, 5s client recv/send timeouts,
`sceNetCtlInit` best-effort, `sin_len` set, bind retried 5x, and
every startup stage notifies + appends to
`/data/mini-ps5-store/backend.log` with errno. Rebuilt ELF (8847)
114,072 bytes, SHA-256
`45dfb516cc70f7c6241855c778740d45a665d4b5236c7d309ed7bc5157472f65`;
Retest then showed errno=48: the hung pre-fix instance still
holds 8846 and Active Processes lists every payload as
`payload.elf`, so it cannot be identified/killed safely.
Default port therefore moved 8846 -> 8847; expect "starting"
then "ready on port 8847", then GET
`http://<PS5-IP>:8847/api/v2/status`.

Download debug 2026-12-28 (live catalog check): only
`mini-ps5-payload.elf` (Diagnostics) exists in
`payload-repo/` on GitHub (200, 111,864 bytes);
`pkg-manager-mini.elf` and `mini-ps5-store.elf` return
**404** — their ELFs were never uploaded, so those installs
cannot succeed until the owner uploads both files with exactly
those names into `payload-repo/`. The console error was still
`download_transport_error` rather than `download_http_404`, so
the SceHttp2 stage also fails before/without a status; the
transport now surfaces stage + sce code in the job error
(`download_transport_error:send=0x...`), logs every stage to
`backend.log`, tolerates already-initialised net, and enables
auto-redirect. Retest Diagnostics first (its URL is live),
then Store/PKG Manager after upload.
