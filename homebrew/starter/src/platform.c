#include "platform.h"
#include <stddef.h>
platform_kind_t platform_detect(void){
#if defined(__linux__)
 return PLATFORM_LINUX;
#elif defined(_WIN32)
 return PLATFORM_WINDOWS;
#elif defined(__APPLE__)
 return PLATFORM_MACOS;
#else
 return PLATFORM_UNKNOWN;
#endif
}
const char *platform_name(platform_kind_t k){
 switch(k){case PLATFORM_LINUX:return "linux";case PLATFORM_WINDOWS:return "windows";
 case PLATFORM_MACOS:return "macos";case PLATFORM_PS5:return "ps5";default:return "unknown";}
}
firmware_version_t platform_firmware_query(void){ firmware_version_t v={-1,-1,0}; return v; }
static int parse_uint(const char **p,int *out){
 if(**p<'0'||**p>'9') return -1;
 int n=0;
 while(**p>='0'&&**p<='9'){ n=n*10+(**p-'0'); if(n>9999) return -1; (*p)++; }
 *out=n; return 0;
}
int firmware_parse(const char *text, firmware_version_t *out){
 if(!text||!out) return -1;
 const char *p=text; int maj,min;
 if(parse_uint(&p,&maj)!=0) return -1;
 if(*p!='.') return -1;
 p++;
 if(parse_uint(&p,&min)!=0) return -1;
 if(*p!='\0') return -1;
 out->major=maj; out->minor=min; out->known=1; return 0;
}
int firmware_compare(firmware_version_t a, firmware_version_t b){
 if(!a.known&&!b.known) return 0;
 if(!a.known) return -1;
 if(!b.known) return 1;
 if(a.major!=b.major) return a.major<b.major?-1:1;
 if(a.minor!=b.minor) return a.minor<b.minor?-1:1;
 return 0;
}
int firmware_is_target(firmware_version_t v){ return v.known&&v.major==14&&v.minor==40; }
