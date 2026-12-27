# Porter build provenance recovery (2026-12-27, from c31e18b)

Question: can the publicly reported retail Slim 14.40 kstuff binary
(ReSo72/kstuff-1440 v1.0.0, sha256
`67baa70188b0949ea905c0090f4bc9f72e9baf39eae5c90e3e3fc8d4f272b4de`,
2,032,824 B) be independently reproduced from public evidence?

Answer: **No, not yet.** Public sources confirm source, flags, SDK
vintage and compiler major version, but the branding patch source,
exact build path, host GCC version and assembler versions are not
published. No rebuild was attempted in this milestone (no new
inputs); no message was sent to the porter.

## Public sources checked 2026-12-27

- ReSo72/kstuff-1440: 9 commits, one branch (master), one tag
  (v1.0.0), no open issues, no CI configuration, no LICENSE.
  Commits: c4b0144 initial verified build (ShellCore skipped,
  DIAG_SKIP_SHELLCORE=1), 28af6d3 credit banner + rebuild,
  65044f2 on-screen notification + rebuild, d5d0462 credits,
  1734119/a3035df/71d7d94 README/video, b637fc8 ShellCore
  enabled + release binary update, 7e2db6f trophies video.
  The current ELF therefore postdates two branding rebuilds and
  the ShellCore enablement; the v1.0.0 tag points at c4b0144,
  which is *not* the tree state that produced the current binary.
- README/build.sh: WSL/Ubuntu, clang/lld/nasm/yasm, SDK v0.50 at
  /opt/ps5-payload-sdk, SQLite 3.46.1, FPKG_A53_LD via
  /usr/lib/llvm-21/bin/ld.lld, flags P2=1/P3=1/ShellCore on,
  source Fenix46 bab8b0e + shared_area patch (byte-no-op under
  these flags, see manifest). Notification string published:
  `kstuff 14.40 by ReSo72 | TG: @abdul00xa | Discord: reso7200`.
  No source diff for the banner/notification is in the repo;
  patches/ contains only 14_40.h and the shared_area patch.
- Release v1.0.0 notes: retail 14.40 verification claims, flags,
  no toolchain versions, no build path, no recipe beyond README.
- Fenix46/kstuff-ng-14.xx issue #33 (77x7, 2026-12-26):
  independent retail 14.40 use of exactly hash 67baa701…2b4de.
  Confirms the published hash is the tested artefact for that
  reporter; says nothing about build inputs.
- Our Clang 21.1.8 + SDK v0.50 attempt (c31e18b): 2,032,920 B,
  96 B larger, comment strings match porter pair (21.1.8/22.1.2).

## Missing-input checklist

| Input | Status | Evidence |
|---|---|---|
| Source base bab8b0e + shared_area patch | confirmed | README, patches/, byte-no-op proven |
| Flags P2/P3/ShellCore, FPKG_A53_LD llvm-21 | confirmed | README/build.sh, release notes |
| SDK v0.50 vintage | confirmed | comment-string pair match at c31e18b |
| Clang 21.1.8 | confirmed | ELF comment string, reproduced |
| Notification string text | confirmed | README verbatim |
| Branding patch source diff (where/how string hooked) | **unknown** | commits 28af6d3/65044f2 change binary only |
| Exact build directory path (embedded) | **unknown** | recipe embeds path; unpublished |
| Host GCC version (HOSTCC) | **unknown** | WSL Ubuntu release unpublished; gcc kind inferred (clang HOSTCC far off size) |
| nasm/yasm versions | **unknown** | named, unversioned |
| lld exact version | inferred | llvm-21 path; 21.1.8 assumed with clang |
| SQLite build flags in SDK | inferred | 3.46.1 named; CI recipe assumed |
| Env vars / timestamps / BuildID inputs | **unknown** | BuildID present; no SOURCE_DATE_EPOCH evidence |
| Licence for porter binary | **unknown** | no LICENSE in repo; do not redistribute |

## Draft request to porter (NOT sent; needs owner approval)

> Hi ReSo72, thanks for the verified 14.40 kstuff build. We're
> documenting reproducible-build provenance for Mini-PS5 and got
> within 96 bytes of your published hash
> 67baa701…2b4de using clang 21.1.8 + SDK v0.50 + your flags.
> To reproduce it exactly we'd need: (1) the source diff for the
> credit banner / startup notification, (2) the build directory
> path embedded in the ELF, (3) host gcc, nasm and yasm versions
> (or your WSL Ubuntu release), and (4) confirmation that
> 67baa701…2b4de is the exact binary you tested on retail Slim
> 14.40. Would you be willing to publish the full build recipe
> (and a LICENSE) in the repo? Happy to credit and link back.

Suggested channel if approved: GitHub issue on
ReSo72/kstuff-1440 (public, searchable) rather than Telegram/
Discord, so the answer becomes part of the public record.

## Verdict

NO-GO unchanged. Exact porter hash remains not independently
reproduced; missing inputs are precisely the branding diff,
build path, host gcc and assembler versions. Next concrete
step: owner-approved request above, or external test report
naming our deterministic hash e455ad24…c0a. HV/Linux unchanged.
Nothing run on a console; porter binary not redistributed.
