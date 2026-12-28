# PKG Manager — Mini PS5 fork

Fork of [itsPLK/ps5-pkg-manager](https://github.com/itsPLK/ps5-pkg-manager)
v1.5.1 at commit `914311f`, GPL-3.0 (see `LICENSE` in this
directory). The web UI is unchanged.

## Why

On a retail PS5 Slim on firmware 14.40 the upstream payload
launched but never stayed running: no notification, no process,
nothing on port 8844, after a boot that included panics and a
storage repair. Upstream has no firmware gate; the likely failure
area is startup order (shortcut install and the initial package
scan ran before the "ready" notification, and a corrupt cache
manifest in `/data/pkgmgr` was parsed at startup).

## Changes (startup only)

- Stage notifications plus a boot log at `/data/pkgmgr/boot.log`,
  so a silent death names the step it died at.
- The HTTP server comes up and "server ready" is notified before
  the home-screen shortcut install and initial scan, which now
  run in a background thread and cannot take the UI down.
- The old-instance kill loop is bounded (10 attempts, then
  continue) instead of potentially looping forever.
- A truncated/corrupt cache manifest is quarantined to
  `manifest.json.corrupt` and treated as an empty cache.
- Version bumped to `1.5.1-mini1`.

## Build

Built 2026-12-28 with the ps5-payload-dev SDK (prospero-clang),
libmicrohttpd 1.0.1 built per `build_deps.sh`, libsmb2 submodule
at `68f1136`, frontend built with `make frontend-build`
(UI source unchanged). Binary image assets (icons, mock covers) and the vendored
public-domain `src/sqlite3.c` amalgamation (9 MB, exceeds the
push limit) are not mirrored in this repository; fetch them
from upstream at the pinned commit to rebuild. Result: `pkg-manager-mini.elf`,
1,971,856 bytes, SHA-256
`240db8524a5b02a18c4b7066dea8e08a47aa021d4669300d1b4005416fb70679`.
Not yet console-verified.

Host tests: pkg_scanner, pkg_cache, pkg_parser, ps5_patch,
installer, leftovers, smb_auth, install_service and
install_queue suites pass. `test_edge_cases` does not compile on
the build host (pre-existing upstream issue: missing
`<signal.h>` for `sig_atomic_t`), unrelated to this fork.
