# Mini PS5 Store backend

Userland backend for native Store integration on 14.40.
See `docs/ps5/PKG-STORE-14.40.md` for the component map.

- `store_backend.{c,h}` — portable C11 core: catalog parse,
  download queue with retry (max 3 attempts), streaming SHA-256
  verification against the catalog checksum, install dispatch,
  mock privileged-daemon interface, health report, status JSON.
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
- `payload_main.c` — PS5 payload on port 8846:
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

Not console-verified yet: SceHttp2 download, file write and both
dispatches need a retail 14.40 run.

Console test 2026-12-28: port 8846 unavailable, no stage info.
Hardened: catalog/queue/buffers static (were ~60KB on the payload
main stack), SIGPIPE ignored, 5s client recv/send timeouts,
`sceNetCtlInit` best-effort, `sin_len` set, bind retried 5x, and
every startup stage notifies + appends to
`/data/mini-ps5-store/backend.log` with errno. Rebuilt ELF
114,072 bytes, SHA-256
`bfeac8f36b995a4a270b35f7775459cfcc5e262085d5c1b9eaccc5d4c0150414`;
retest pending: expect "starting" then "ready on port 8846"
notifications, or a stage failure with errno.
