#include "../src/hwcompat.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

/* Hardware compat checker: parse a key:value report and compare it
 * against the documented PS5 Slim spec. The report side is
 * host-measured or unverified text; the spec side is
 * documented-not-measured. Matching is never PS5 detection. */

static const char *documented_report =
 "model: PS5 Slim (documented spec, not measured)\n"
 "cpu: AMD Oberon, 8c/16t Zen 2 up to 3.5 GHz\n"
 "gpu: RDNA 2, 36 CU up to 2.23 GHz\n"
 "ram_mb: 16384\n"
 "storage_gb: 1000\n"
 "firmware: 14.40\n"
 "source: documented-not-measured\n";

static const char *host_report =
 "host_os: Ubuntu\n"
 "host_os_version: 24.04 (kernel 6.8.0)\n"
 "host_arch: x86_64\n"
 "host_cpu: AMD EPYC 9D25 126-Core Processor\n"
 "host_cpu_logical: 4\n"
 "host_ram_total_mb: 7997\n"
 "host_ram_available_mb: 195\n"
 "host_class: generic (host-measured)\n"
 "source: host-measured (measured on this host, not a PS5)\n";

int main(void){
 hwcompat_report_t rep;
 hwcompat_result_t res;
 char buf[8192];

 /* documented spec report: every compared field matches, the
    absent arch/cores/threads stay unknown, strict then fails */
 assert(hwcompat_parse_report(documented_report,&rep)==0);
 assert(rep.present&HWCOMPAT_HAS_CPU);
 assert(rep.present&HWCOMPAT_HAS_RAM);
 assert(rep.ram_mb==16384&&rep.storage_gb==1000);
 assert(strcmp(rep.firmware,"14.40")==0);
 assert(strcmp(rep.source,"documented-not-measured")==0);
 assert(rep.unknown_keys==0&&rep.malformed_lines==0);
 assert(hwcompat_compare(&rep,0,&res)==0);
 assert(res.mismatch_count==0);
 assert(res.cpu==HWCOMPAT_FIELD_MATCH);
 assert(res.gpu==HWCOMPAT_FIELD_MATCH);
 assert(res.ram==HWCOMPAT_FIELD_MATCH);
 assert(res.storage==HWCOMPAT_FIELD_MATCH);
 assert(res.firmware==HWCOMPAT_FIELD_MATCH);
 assert(res.arch==HWCOMPAT_FIELD_UNKNOWN);
 assert(res.unknown_count==3); /* arch, cores, threads */
 assert(hwcompat_compare(&rep,1,&res)==1); /* strict: unknowns fail */
 assert(hwcompat_format_result(&rep,&res,buf,sizeof buf)>0);
 assert(strstr(buf,"documented-not-measured"));
 assert(strstr(buf,"not PS5 detection"));
 assert(strstr(buf,"ram_mb: report=16384 documented=16384"));
 assert(hwcompat_format_result(&rep,&res,buf,16)==-1);
 assert(hwcompat_format_result(NULL,&res,buf,sizeof buf)==-1);

 /* host-measured report: arch matches, cpu/threads/ram differ,
    storage/gpu/firmware unknown; mismatch is flagged, and the
    host-measured source label is carried through verbatim */
 assert(hwcompat_parse_report(host_report,&rep)==0);
 assert(rep.unknown_keys==0&&rep.malformed_lines==0);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.arch==HWCOMPAT_FIELD_MATCH);
 assert(res.cpu==HWCOMPAT_FIELD_MISMATCH);
 assert(res.cpu_threads==HWCOMPAT_FIELD_MISMATCH);
 assert(res.ram==HWCOMPAT_FIELD_MISMATCH);
 assert(res.storage==HWCOMPAT_FIELD_UNKNOWN);
 assert(res.gpu==HWCOMPAT_FIELD_UNKNOWN);
 assert(res.firmware==HWCOMPAT_FIELD_UNKNOWN);
 assert(res.match_count==1&&res.mismatch_count==3);
 assert(hwcompat_format_result(&rep,&res,buf,sizeof buf)>0);
 assert(strstr(buf,"host-measured (measured on this host, not a PS5)"));
 assert(strstr(buf,"MISMATCH"));
 assert(strstr(buf,"never")); /* never measured from a PS5 */

 /* full match incl. arch/cores/threads: strict passes too.
    AMD64 is x86_64 under another name; RAM/storage bands apply. */
 const char *full =
  "arch: AMD64\n"
  "cpu_cores: 8\n"
  "cpu_threads: 16\n"
  "cpu: AMD Oberon, 8c/16t Zen 2 up to 3.5 GHz\n"
  "gpu: RDNA 2, 36 CU up to 2.23 GHz\n"
  "ram_mb: 16000\n"      /* within +/-1024 of 16384 */
  "storage_gb: 931\n"    /* GiB-style figure, within +/-100 */
  "firmware: 14.40\n";
 assert(hwcompat_parse_report(full,&rep)==0);
 assert(hwcompat_compare(&rep,1,&res)==0);
 assert(res.match_count==8&&res.unknown_count==0);
 /* just outside the bands mismatches again */
 assert(hwcompat_parse_report("ram_mb: 15359\nstorage_gb: 899\n",
        &rep)==0);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.ram==HWCOMPAT_FIELD_MISMATCH);
 assert(res.storage==HWCOMPAT_FIELD_MISMATCH);

 /* key=value form, comments, unknown keys, malformed lines,
    last value wins, "unknown" means not measured */
 const char *messy =
  "# rehearsal host\n"
  "\n"
  "arch=aarch64\n"
  "host_cpu_logical: unknown\n"
  "ram_mb: 8192\n"
  "ram_mb: 16384\n"            /* last wins */
  "favourite_colour: blue\n"   /* unknown key, ignored */
  "this line has no separator\n";
 assert(hwcompat_parse_report(messy,&rep)==0);
 assert(rep.unknown_keys==1&&rep.malformed_lines==1);
 assert(!(rep.present&HWCOMPAT_HAS_CPU_THREADS));
 assert(rep.ram_mb==16384);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.arch==HWCOMPAT_FIELD_MISMATCH);
 assert(res.cpu_threads==HWCOMPAT_FIELD_UNKNOWN);
 assert(res.ram==HWCOMPAT_FIELD_MATCH);

 /* firmware: only exactly 14.40 matches; never an update prompt */
 assert(hwcompat_parse_report("firmware: 13.60\n",&rep)==0);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.firmware==HWCOMPAT_FIELD_MISMATCH);
 assert(hwcompat_format_result(&rep,&res,buf,sizeof buf)>0);
 assert(strstr(buf,"never update"));

 /* PS4-Linux host class string is just a differing CPU here:
    flagged as mismatch, never relabelled as anything else */
 assert(hwcompat_parse_report(
  "host_arch: x86_64\n"
  "host_cpu: AMD LVP2C-A0\n"
  "host_cpu_logical: 8\n"
  "host_ram_total_mb: 6922\n",&rep)==0);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.arch==HWCOMPAT_FIELD_MATCH);
 assert(res.cpu==HWCOMPAT_FIELD_MISMATCH);

 /* invalid input: NULL/empty/no recognised fields/source only */
 assert(hwcompat_parse_report(NULL,&rep)==-1);
 assert(hwcompat_parse_report("",&rep)==-1);
 assert(hwcompat_parse_report("hello\nworld\n",&rep)==-1);
 assert(hwcompat_parse_report("source: host-measured\n",&rep)==-1);
 assert(hwcompat_parse_report(documented_report,NULL)==-1);
 assert(hwcompat_compare(NULL,0,&res)==-1);
 assert(hwcompat_compare(&rep,0,NULL)==-1);

 /* status names stable, never NULL */
 assert(strcmp(hwcompat_field_status_name(HWCOMPAT_FIELD_MATCH),
        "match")==0);
 assert(strcmp(hwcompat_field_status_name(HWCOMPAT_FIELD_MISMATCH),
        "MISMATCH")==0);
 assert(strcmp(hwcompat_field_status_name(HWCOMPAT_FIELD_UNKNOWN),
        "unknown")==0);

 /* the two real report formatters round-trip through the parser */
 hwinfo_t doc;
 hwinfo_ps5_slim_documented(&doc);
 assert(hwinfo_format_report(&doc,buf,sizeof buf)>0);
 assert(hwcompat_parse_report(buf,&rep)==0);
 assert(hwcompat_compare(&rep,0,&res)==0);
 host_hwinfo_t host;
 memset(&host,0,sizeof host);
 strcpy(host.os_name,"Ubuntu");
 strcpy(host.os_version,"24.04");
 strcpy(host.arch,"x86_64");
 strcpy(host.cpu_model,"AMD Ryzen 5 5600");
 host.cpu_logical=12;
 host.ram_total_mb=32768;
 assert(hwinfo_host_format_report(&host,buf,sizeof buf)>0);
 assert(hwcompat_parse_report(buf,&rep)==0);
 assert(hwcompat_compare(&rep,0,&res)==1);
 assert(res.arch==HWCOMPAT_FIELD_MATCH);
 assert(res.cpu_threads==HWCOMPAT_FIELD_MISMATCH);
 assert(strstr(rep.source,"host-measured"));

 puts("test_hwcompat: all tests passed");
 return 0;
}
