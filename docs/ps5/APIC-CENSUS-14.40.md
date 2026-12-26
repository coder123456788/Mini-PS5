# APICBASE/x2APIC census (offline, 2026-12-26)

Static source census only. No exploit work, no console testing.
Missing references are not evidence of a vulnerability.

## Trees checked (HEAD, date)

| Tree | HEAD | Date | APICBASE/x2APIC hits |
|---|---|---|---|
| ps5-linux/ps5-linux-loader | 14276a7 | 2026-11-28 | APICBASE write, 6.50/7.xx files only |
| soniciso1/ps5-linux (fork) | 5b3ce9c | 2026-12-03 | same 6/7.xx files |
| EchoStretch/kstuff-ng | 9f6636e | 2026-12-26 | comment only (APIC/TSS slot) |
| Fenix46/kstuff-ng-14.23 | a71eb42 | 2026-12-26 | comment only; 14.40 profile, zero APIC refs |
| BreadJS/elnino | e58691e | 2026-12-25 | none |
| PS5Dev/Byepervisor-Reborn | ea04f71 | 2026-10-12 | none |
| ps5-payload-dev/sdk, elfldr | dfcd88c, 569a642 | 2026-12-23/11-19 | none |
| gzimbric/ps5-hv-bypass-porting | 0a7f263 | 2026-10-14 | comment only |

## Findings

- The only APICBASE (MSR 0x1B) writes in any tree are in the loader's
  6.50/7.xx HV-defeat path (`source/hv_defeat_0607.c:54-56`,
  `shellcode_0607/main.c:46-56`; firmware gate 0x0650 / 0x0700-0x07FF
  in `get_hv_stack`). No tree writes or reads APICBASE on >= 8.00,
  and none on 14.xx. x2APIC MSR range (0x800-0x85F) and APIC MMIO:
  zero references anywhere (hits were firmware constants).
- `FUN_AS_LAPIC_EOI` offsets exist for early firmwares and are marked
  "not needed" later; EOI is a guest-kernel function, not APIC
  identity configuration, and says nothing about 0x1B protection.
- Disclosure (TheFloW, disclosed 2026-06-30, PSDevWiki Vulnerabilities
  oldid=4804, crawled 2026-12-26): bug <= 7.61, patched since 8.00.
  Documented root cause is HV IDT handling without IST (7.61 HV
  snippet); APICBASE BSP-flag write was the trigger that enabled
  security interrupts. The 8.00 patch mechanism is **not documented**:
  MSRPM protection of 0x1B, IDT/IST fix, and BSP/security-interrupt
  filtering are indistinguishable from public evidence.
- Capability vs configuration: Zen 2 APICBASE is architecturally
  ring-0 writable; whether the PS5 guest configuration intercepts it
  is a firmware MSRPM question. <= 2.70 MSRPM exists (PSDevWiki
  Hypervisor, crawled 2026-12-26) but 0x1B coverage is in an external
  parsed paste that could not be retrieved (direct fetch bot-blocked;
  only the parser script gist is public). No 14.xx MSRPM evidence.
- 14.40: Fenix46 tree has a 14.40 offsets profile and zero APIC
  references. That establishes nothing about APIC state on Slim 14.40.

## Confidence / unresolved

High confidence: no public >= 8.00 APICBASE usage exists in the
maintained trees above; 8.00 boundary is real but its mechanism is
undocumented. Unresolved: MSRPM 0x1B bit at any firmware; whether
guest APICBASE writes are intercepted, masked, or delivered on 14.40.

## Kill-criterion result

**Not triggered, and success criterion also not met.** No authoritative
evidence shows the APIC boundary protected >= 8.00 (kill), but the
census also found no >= 8.00 APICBASE writes succeeding and no MSRPM
showing 0x1B unprotected (success). Avenue parked by exhaustion:
offline artifacts cannot move this further. Watch trigger: primary
disclosure of the 8.00 patch shape or an MSRPM dump from >= 8.00.
No weakness claimed; undocumented != vulnerable.
