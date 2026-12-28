# Mini PS5 Store backend

Userland backend for native Store integration on 14.40.
See `docs/ps5/PKG-STORE-14.40.md` for the component map.

- `store_backend.{c,h}` — portable C11 core: catalog parse,
  download queue, install-request builders, mock privileged-daemon
  interface, health report, status JSON. No privileged operations.
- `payload_main.c` — PS5 payload serving `GET /api/v2/status` on
  port 8846 with daemon mocked absent (honest health).
- `tests/` — host tests: parse, queue transitions, duplicates,
  request building, daemon absent/ready/error, health, JSON.

```sh
make test
PS5_PAYLOAD_SDK=/path/to/sdk make payload
```
