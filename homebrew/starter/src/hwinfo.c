#include "hwinfo.h"
#include <stdio.h>
void hwinfo_ps5_slim_documented(hwinfo_t *i){
 i->model="PS5 Slim (documented spec, not measured)";
 i->cpu="AMD Oberon, 8c/16t Zen 2 up to 3.5 GHz";
 i->gpu="RDNA 2, 36 CU up to 2.23 GHz";
 i->ram_mb=16384; i->storage_gb=1000;
 i->firmware.major=14; i->firmware.minor=40; i->firmware.known=1;
 i->measured=0;
}
int hwinfo_format_report(const hwinfo_t *i, char *buf, size_t n){
 if(!i||!buf||n==0) return -1;
 char fw[32];
 if(i->firmware.known) snprintf(fw,sizeof fw,"%d.%02d",i->firmware.major,i->firmware.minor);
 else snprintf(fw,sizeof fw,"unknown");
 int w=snprintf(buf,n,
  "model: %s\ncpu: %s\ngpu: %s\nram_mb: %d\nstorage_gb: %d\nfirmware: %s\nsource: %s\n",
  i->model?i->model:"unknown", i->cpu?i->cpu:"unknown", i->gpu?i->gpu:"unknown",
  i->ram_mb, i->storage_gb, fw, i->measured?"measured":"documented-not-measured");
 if(w<0||(size_t)w>=n) return -1;
 return w;
}
