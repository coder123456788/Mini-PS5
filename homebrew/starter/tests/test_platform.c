#include "../src/platform.h"
#include "../src/hwinfo.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){
 firmware_version_t v;
 assert(firmware_parse("14.40",&v)==0 && v.known && firmware_is_target(v));
 assert(firmware_parse("13.60",&v)==0 && !firmware_is_target(v));
 assert(firmware_parse("14",&v)!=0);
 assert(firmware_parse("14.40x",&v)!=0);
 assert(firmware_parse("",&v)!=0);
 assert(firmware_parse(NULL,&v)!=0);
 firmware_version_t a={13,60,1}, b={14,40,1}, u={-1,-1,0};
 assert(firmware_compare(a,b)<0 && firmware_compare(b,a)>0 && firmware_compare(b,b)==0);
 assert(firmware_compare(u,a)<0 && firmware_compare(u,u)==0);
 assert(!platform_firmware_query().known); /* stub must not invent firmware */
 assert(strcmp(platform_name(PLATFORM_PS5),"ps5")==0);
 assert(strcmp(platform_name(PLATFORM_UNKNOWN),"unknown")==0);
 hwinfo_t h; hwinfo_ps5_slim_documented(&h);
 assert(h.measured==0 && h.ram_mb==16384 && firmware_is_target(h.firmware));
 char buf[512]; int w=hwinfo_format_report(&h,buf,sizeof buf);
 assert(w>0 && strstr(buf,"firmware: 14.40") && strstr(buf,"documented-not-measured"));
 char small[8]; assert(hwinfo_format_report(&h,small,sizeof small)<0);
 h.firmware.known=0; assert(hwinfo_format_report(&h,buf,sizeof buf)>0 && strstr(buf,"firmware: unknown"));

 /* host parsers: pure text, no real /proc needed */
 char model[128]; int logical=0;
 const char *cpuinfo=
  "processor\t: 0\nvendor_id\t: GenuineIntel\n"
  "model name\t: Test CPU 3000 @ 3.00GHz\n"
  "processor\t: 1\nmodel name\t: Test CPU 3000 @ 3.00GHz\n";
 assert(hwinfo_parse_cpuinfo(cpuinfo,model,sizeof model,&logical)==0);
 assert(strcmp(model,"Test CPU 3000 @ 3.00GHz")==0 && logical==2);
 assert(hwinfo_parse_cpuinfo("no fields here\n",model,sizeof model,&logical)==-1);
 assert(hwinfo_parse_cpuinfo(NULL,model,sizeof model,&logical)==-1);
 assert(hwinfo_parse_cpuinfo("",NULL,0,NULL)==-1);
 long long total=0,avail=0;
 assert(hwinfo_parse_meminfo("MemTotal:       16384000 kB\n"
                             "MemFree:         1024000 kB\n"
                             "MemAvailable:    8192000 kB\n",&total,&avail)==0);
 assert(total==16000 && avail==8000);
 assert(hwinfo_parse_meminfo("SwapTotal: 0 kB\n",&total,&avail)==-1);
 assert(total==0 && avail==0); /* unknown, not invented */
 char osname[64],osver[128];
 assert(hwinfo_parse_os_release("PRETTY_NAME=\"Test OS 1.0\"\n"
                                "NAME=\"Test OS\"\nVERSION_ID=\"1.0\"\n",
                                osname,sizeof osname,osver,sizeof osver)==0);
 assert(strcmp(osname,"Test OS")==0 && strcmp(osver,"1.0")==0);
 /* fallbacks: PRETTY_NAME / VERSION, unquoted */
 assert(hwinfo_parse_os_release("PRETTY_NAME=Fallback OS\nVERSION=2.5 LTS\n",
                                osname,sizeof osname,osver,sizeof osver)==0);
 assert(strcmp(osname,"Fallback OS")==0 && strcmp(osver,"2.5 LTS")==0);
 assert(hwinfo_parse_os_release("ID=nothing\n",osname,sizeof osname,osver,sizeof osver)==-1);

 /* measured host query: this PC, clearly not a PS5 */
 host_hwinfo_t host;
 assert(hwinfo_host_query(NULL)==-1);
 assert(hwinfo_host_query(&host)==0);
 assert(host.os_name[0] && strcmp(host.os_name,"unknown")!=0);
 assert(host.arch[0] && strcmp(host.arch,"unknown")!=0);
 assert(host.cpu_logical>0);
 assert(host.ram_total_mb>0);
 char report[1024];
 int rw=hwinfo_host_format_report(&host,report,sizeof report);
 assert(rw>0 && (size_t)rw==strlen(report));
 assert(strstr(report,"host_os: ") && strstr(report,"host_cpu: "));
 assert(strstr(report,"host-measured") && strstr(report,"not a PS5"));
 /* host report must never carry documented PS5 spec values */
 assert(!strstr(report,"Oberon") && !strstr(report,"PS5 Slim"));
 assert(hwinfo_host_format_report(&host,small,sizeof small)<0);
 assert(hwinfo_host_format_report(NULL,report,sizeof report)<0);
 puts("platform tests passed");
 return 0;
}
