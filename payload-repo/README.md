# Mini PS5 payload repository

A custom payload repository (source) for itsPLK's PS5 Payload
Manager, containing Mini PS5 payloads built from source in this
repository, plus one clearly-labelled GPL-3.0 fork (PKG
Manager, source included). No exploit or kernel payloads are
distributed here.

Format follows `CUSTOM_REPOSITORIES.md` in
[itsPLK/ps5-payload-manager](https://github.com/itsPLK/ps5-payload-manager)
at commit `f4f014e` (Payload Manager v0.6.6): a top-level `name`
and `payloads` array; each item requires `name`, `filename` and a
direct `url`, and may carry `id`, `version`, `last_update`,
`description`, `category`, a SHA-256 `checksum` (verified by the
manager on every download), `author`, `details_url` and `source`.

## Add this source

In Payload Manager on the PS5:

1. Open **Settings** (gear icon).
2. Select **Manage Sources**.
3. Select **Add Source**.
4. Paste this URL and press **Add**:

   ```
   https://raw.githubusercontent.com/coder123456788/Mini-PS5/main/payload-repo/payloads.json
   ```

5. The **Mini PS5 Payloads** catalog appears; install
   **Mini PS5 Diagnostics** from it like any other payload.

## Contents

| Payload | Version | Size | SHA-256 |
| --- | --- | --- | --- |
| Mini PS5 Diagnostics (`mini-ps5-payload.elf`) | v0.1.0 | 111,864 bytes | `e36166248d23cc270e6639d8b581ea819ea829088823d60885742718f08fde54` |
| PKG Manager (Mini PS5 fork) (`pkg-manager-mini.elf`) | v1.5.1-mini1 | 1,971,856 bytes | `240db8524a5b02a18c4b7066dea8e08a47aa021d4669300d1b4005416fb70679` |

The diagnostics payload is read-only: it queries the hardware
model name and CPU temperature and shows them in a system
notification. It writes no files and changes no settings. It is
built from [`homebrew/payload/`](../homebrew/payload/README.md)
with the pinned SDK and inputs recorded there; the hash above is
the recorded, reproduced build result. It is **console-verified**:
on 2026-12-28 it was installed and launched from this repository
via Payload Manager on a retail PS5 Slim on firmware 14.40, and
showed the notification "Mini PS5 payload: CFI-2016 B01Y, CPU 68 C".

## Hosting note

`payloads.json` downloads the ELF from
`payload-repo/mini-ps5-payload.elf` in this repository. The ELF is
this project's own Apache-2.0-licensed build. If that file is
missing, the catalog still loads but the download fails until the
ELF is uploaded to that exact path; verify its SHA-256 matches
the table above after uploading.

## Validate

```sh
python3 payload-repo/validate.py
```

Checks the catalog JSON structure, required fields, checksum
format, and — when `mini-ps5-payload.elf` sits beside the catalog
locally — that its SHA-256 matches the catalog checksum.

The PKG Manager fork keeps the upstream UI unchanged and only
hardens startup (stage notifications and boot log, shortcut/scan
in the background after the web UI is up, bounded old-instance
kill, corrupt cache treated as empty) after the upstream build
would not stay running on firmware 14.40. Fork source and
GPL-3.0 licence are in
[`pkg-manager-fork/`](pkg-manager-fork/FORK.md). It is **not yet
console-verified**; its ELF must be uploaded to
`payload-repo/pkg-manager-mini.elf` before the catalog download
works, and its SHA-256 verified against the table above.
