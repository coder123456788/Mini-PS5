# 14.40 Linux support — trigger watch

Status document for issue #8 (M3). Checked **2026-12-26**.
This document contains no exploit steps. It defines what would have to
change, in primary sources, before any Linux boot attempt on the
target console (PS5 Slim, firmware **14.40**, automatic updates off)
is even considered.

## Verdict as of 2026-12-26: trigger NOT fired

- The primary loader project, `ps5-linux/ps5-linux-loader`, lists
  supported Phat/Slim firmwares as selected versions from **3.00
  through 13.60** (Pro: selected 11.00–13.60). Firmware **14.40 is
  not listed**. Its FAQ states explicitly that firmwares **>= 14.00
  will not be supported**. Downgrading is not possible.
  - Source: https://github.com/ps5-linux/ps5-linux-loader
    (README firmware table + FAQ; `main` at
    `14276a7bdbd735c3b87dcd80a7deabbf351aa0b3`, latest commit
    2026-11-28, checked 2026-12-26).
- No credible primary source found on 2026-12-26 announces a
  hypervisor escape covering 14.40, or loader integration for it.
  The loader relies on patched hypervisor vulnerabilities; without
  an HV escape for 14.40 there is no path from a homebrew entry
  point to booting a Linux kernel.
- A 14.40 homebrew/jailbreak entry point does exist in primary
  sources (e.g. `BreadJS/elnino` lists 14.40 as supported,
  checked 2026-12-26: https://github.com/BreadJS/elnino). That is
  userland/kernel-level access for payloads. It is **not** a
  hypervisor escape and **not** Linux support. See false-positive
  rules below.

Therefore: preserve firmware 14.40, keep automatic updates off,
and do not attempt a Linux boot. M4 stays gated.

## Exact trigger criteria

The trigger fires only when **all** of the following hold, verified
in primary sources (the upstream repository itself, not news,
forums, videos, or mirrors):

1. **Explicit 14.40 Slim coverage.** The loader's own firmware
   table/README (or release notes in the upstream repo) lists
   **14.40** for **PS5 Slim** specifically — not just "14.xx",
   not only Phat, not only Pro, not only a neighbouring version
   such as 14.42.
2. **Hypervisor escape basis.** The same primary source states the
   support rests on a hypervisor escape (or equivalent mechanism)
   that works on 14.40 — i.e. the mechanism that lets the loader
   hand the machine to a Linux kernel, not merely run payloads
   inside PS5 OS.
3. **Loader integration shipped.** There is a concrete artefact in
   the upstream repo: a tagged release or a commit on the default
   branch that adds the 14.40 support, with the README/FAQ updated
   to match (the current ">= 14.00: No" FAQ entry removed or
   revised). A branch, fork, or unmerged PR alone is not enough.
4. **Retail hardware evidence.** The primary source reports testing
   on retail hardware at 14.40 (ideally Slim). Devkit-only or
   "should work" claims do not fire the trigger.
5. **No downgrade/update requirement.** Using it must not require
   updating past 14.40 or downgrading (impossible). If support
   lands only for a higher firmware, that is a separate decision
   for the console owner, not an automatic trigger.

An alternative path to the same trigger: a credible HV-escape
release from its own primary repository explicitly covering
14.40 Slim **plus** loader integration meeting criteria 1, 3, 4, 5
above. An HV escape announcement alone, without loader
integration, is a "watch closely" event, not a fired trigger.

## Watch checklist

Check, in this order, recording date + commit/tag checked:

- [ ] `ps5-linux/ps5-linux-loader` README firmware table — is
      14.40 listed for Slim?
- [ ] Same repo FAQ — has the ">= 14.00 will not be supported"
      answer changed?
- [ ] Same repo releases/tags and default-branch commits since
      `14276a7b` (2026-11-28) — any 14.40/HV-escape change?
- [ ] Known forks only as leads (never as proof): if a fork claims
      14.40, wait for upstream merge/release before treating it as
      real.
- [ ] Primary repos of any newly announced HV-escape research —
      explicit 14.40 Slim coverage + loader integration?
- [ ] Confirm target console still on 14.40 with automatic updates
      off before any further step.

Cadence: re-check when credible scene news appears, or at a
regular low-frequency interval. Update issue #8 **only** on a
primary-source change (per its acceptance criteria); do not post
speculation as fact. Issue #8 stays open until the trigger fires.

## False-positive rules

None of the following fire the trigger, however they are headlined:

- **Jailbreak / entry point for 14.40** (WebKit or otherwise),
  ELF/payload loaders, homebrew enablers, kstuff-style payloads,
  backup/game mounting. These run inside PS5 OS; Linux boot needs
  the hypervisor escape + loader integration above.
- **"14.xx supported"** without 14.40 named, or support for
  14.42/other versions only.
- **Forks, mirrors, re-uploads, or renamed builds** of the loader
  claiming extra firmware support, without upstream adoption and
  retail-hardware evidence.
- **News articles, forum threads, videos, social posts** as the
  sole source. They are leads to check against the primary repo,
  never proof.
- **Unreleased/private HV claims** ("highest unreleased HV is
  X"), deadlines, or teasers. Only shipped, verifiable artefacts
  count.
- **Linux userspace progress elsewhere** (VM, Mini PS4 rehearsal,
  other consoles) — useful preparation, zero evidence about
  14.40 boot capability.
- **Version-number proximity**: support up to 13.60 does not imply
  14.40 is close; the loader project itself says >= 14.00 is not
  planned.

## If the trigger ever fires

1. Re-verify criteria 1–5 against the primary repo on the day.
2. Update this document and issue #8 with the exact commit/tag,
   then close #8 and un-gate M4.
3. Only then prepare boot media following upstream instructions,
   and plan the first boot with log capture (see `docs/ROADMAP.md`
   M4). Nothing in this document authorises skipping that review.
