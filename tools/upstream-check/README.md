# Upstream check — 14.40 / >=14.00 support watch

Automates the low-frequency re-check described in
[`docs/TRIGGER-WATCH.md`](../../docs/TRIGGER-WATCH.md). It reads the
public READMEs of the two documented primary sources and compares
them with the checked-in [`baseline.json`](baseline.json):

| Source | Role | Baseline (checked 2026-12-26) |
|---|---|---|
| [`ps5-linux/ps5-linux-loader`](https://github.com/ps5-linux/ps5-linux-loader) README (`main`, commit `14276a7`) | Primary: supported-firmware list + FAQ | Selected firmwares up to **13.60**; FAQ answers support for **>=14.00** with "No"; **14.40 not listed** |
| [`ps5-linux/ps5-linux-patches`](https://github.com/ps5-linux/ps5-linux-patches) README (`main`, commit `ec8fd5c`) | Secondary: kernel patch set, no firmware list | Scanned only for an explicit non-negated 14.xx mention |

The target console is a PS5 Slim on firmware **14.40**, preserved
with automatic updates off. Nothing in this tool is a reason to
update it. The tool contains no exploit or boot instructions, sends
no notifications by itself, and collects no personal data — it only
fetches two public README files (or reads local fixtures).

## Exit-code contract

| Exit | Meaning |
|---|---|
| `0` | No trigger. 14.40 / >=14.00 support has not appeared. A non-trigger diff (e.g. a firmware below 14.00 added or removed) may still be printed. |
| `2` | **Trigger signal**: 14.40 or any >=14.00 firmware appears in the loader's supported list, a `14.xx` / `>=14.00` entry appears there, the FAQ ">=14.00 supported? No" answer changed or disappeared, or the patches README gained a non-negated 14.xx mention. |
| `1` | Error: fetch failure, unreadable file, or a README whose firmware section cannot be parsed (layout changed). |

Exit `2` is an early warning, **not proof of support**. Before
acting on it, verify all five criteria in `docs/TRIGGER-WATCH.md`
(explicit 14.40 Slim coverage, hypervisor-escape basis, shipped
loader integration, retail-hardware evidence, no update/downgrade
requirement) in the primary repository. A jailbreak/entry point for
14.40, a fork, or secondary reporting never fires this trigger by
itself — and if a signal turns out to be a README restructure,
update `baseline.json` (with the new checked date and commit) so
the alert does not repeat.

Parsing is scoped to the loader README's firmware section and its
bullet/table lines, with negated lines skipped, so the baseline
FAQ's own ">=14.00 … No" and version numbers elsewhere in the
README cannot look like supported firmwares.

## Usage

Python 3, standard library only, no installation:

```sh
# Live check (fetches both upstream READMEs)
python3 tools/upstream-check/upstream_check.py

# Offline check against local files (used by the tests)
python3 tools/upstream-check/upstream_check.py \
    --from-file tools/upstream-check/tests/fixtures/readme-baseline.md \
    --patches-from-file tools/upstream-check/tests/fixtures/patches-baseline.md

# Machine-readable result
python3 tools/upstream-check/upstream_check.py --json

# Silent unless trigger or error (for cron)
python3 tools/upstream-check/upstream_check.py --quiet
```

Useful flags: `--no-patches` (loader only), `--strict` (a patches
fetch failure becomes exit `1`; by default it is a warning, since
the loader is the primary source), `--baseline PATH`,
`--url` / `--patches-url` overrides, `--timeout SECONDS`.
Run with `--help` for the full list.

## Tests (offline, no network)

```sh
python3 -m unittest discover -s tools/upstream-check/tests -v
```

Fixtures in `tests/fixtures/` cover the baseline README (exit 0, no
diff, FAQ "No" not mistaken for support), a hypothetical trigger
README listing 14.40 for Phat/Slim (exit 2), and an unparseable
README (exit 1), plus parser edge cases (negated lines, `14.xx`
wildcard, patches mentions).

## Cron: weekly, silent unless exit 2

Check weekly at most — upstream support, if it ever arrives, will
not be a same-day emergency, and the console stays on 14.40 either
way. The wrapper below logs every run locally, stays silent on
exit `0`, logs exit `1` without notifying (a transient fetch failure
is not news; investigate only if it repeats), and notifies **only**
on exit `2`, so there is no spam:

```sh
#!/bin/sh
# ~/bin/mini-ps5-upstream-check.sh -- adjust paths and the notify line.
cd /path/to/Mini-PS5 || exit 1
out=$(python3 tools/upstream-check/upstream_check.py --quiet 2>&1)
code=$?
mkdir -p ~/.local/state/mini-ps5
printf '%s exit=%s\n%s\n' "$(date -Is)" "$code" "$out" \
    >> ~/.local/state/mini-ps5/upstream-check.log
if [ "$code" -eq 2 ]; then
    # Replace with your own notifier (mail, chat webhook, desktop, ...).
    printf 'Mini-PS5 upstream trigger signal -- verify docs/TRIGGER-WATCH.md\n%s\n' \
        "$out" | mail -s 'Mini-PS5 upstream trigger signal' you@example.com
fi
exit 0
```

```cron
# Weekly, Monday 09:17 local time. Output is handled by the wrapper.
17 9 * * 1  ~/bin/mini-ps5-upstream-check.sh
```

After a genuine, manually verified change, update `baseline.json`
(checked date, upstream commit, supported lists, FAQ answer) and
`docs/TRIGGER-WATCH.md` together, so the next weekly run compares
against the new reality instead of re-alerting.

## Hypervisor disclosure watch

`hv_watch.py` extends this tool: primary-source registry
(`hv_sources.json`), explicit 14.40 classification
(trigger/watch/ignore), dedupe via `hv_state.json`, historical +
synthetic fixture tests. See
[`docs/ps5/HV-DISCLOSURE-WATCH.md`](../../docs/ps5/HV-DISCLOSURE-WATCH.md).
Run both: `upstream_check.py --hv`.
