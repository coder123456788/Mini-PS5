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
 puts("platform tests passed");
 return 0;
}
