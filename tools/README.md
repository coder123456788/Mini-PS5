# Tools
Helper scripts for research and development.

- [`upstream-check/`](upstream-check/README.md) — watches the
  `ps5-linux-loader` / `ps5-linux-patches` READMEs against a
  checked-in baseline for any 14.40 / >=14.00 support signal
  (exit 0 = no trigger, 2 = trigger signal, 1 = error).
  See `docs/TRIGGER-WATCH.md`.

- [`baseline/`](baseline/README.md) — machine-readable privilege
  matrix for Slim 14.40 + validator enforcing no Linux/HV claim
  without trigger evidence (39 tests).

- [`research-corpus/`](research-corpus/README.md) — safe static claim indexer over local public docs (no network/execution, unknown stays unknown).
