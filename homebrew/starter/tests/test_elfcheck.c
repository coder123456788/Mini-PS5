#include "../src/elfcheck.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static void w16(uint8_t*p,uint16_t v){p[0]=v;p[1]=v>>8;}
static void w32(uint8_t*p,uint32_t v){for(int i=0;i<4;i++)p[i]=v>>(8*i);}
static void w64(uint8_t*p,uint64_t v){for(int i=0;i<8;i++)p[i]=v>>(8*i);}
static size_t make(uint8_t*b){memset(b,0,512);memcpy(b,"\x7f""ELF",4);
 b[4]=2;b[5]=1;b[6]=1;w16(b+16,3);w16(b+18,62);w32(b+20,1);
 w64(b+24,0x1000);w64(b+32,64);w16(b+52,64);w16(b+54,56);w16(b+56,1);
 uint8_t*p=b+64;w32(p,1);w32(p+4,5);w64(p+8,0);w64(p+16,0x1000);
 w64(p+24,0x1000);w64(p+32,512);w64(p+40,512);w64(p+48,0x1000);return 512;}
int main(void){uint8_t b[512];elfcheck_report_t r;char buf[256];
 size_t n=make(b);assert(elfcheck_validate(b,n,&r)==0);
 assert(r.load_segments==1&&r.exec_segments==1&&!r.has_build_id);
 assert(elfcheck_format_report(&r,buf,sizeof buf)>0);
 b[0]=0;assert(elfcheck_validate(b,n,&r)==1&&r.issues&ELFCHECK_ISSUE_BAD_MAGIC);
 n=make(b);w64(b+24,0x9000);
 assert(elfcheck_validate(b,n,&r)==1&&r.issues&ELFCHECK_ISSUE_ENTRY_OUTSIDE);
 n=make(b);w64(b+64+32,99999);
 assert(elfcheck_validate(b,n,&r)==1&&r.issues&ELFCHECK_ISSUE_SEGMENT_OOB);
 n=make(b);w32(b+64+4,7);
 assert(elfcheck_validate(b,n,&r)==0&&r.warning_count==1);
 assert(elfcheck_validate(NULL,0,&r)==1);
 assert(!strcmp(elfcheck_issue_name(ELFCHECK_ISSUE_BAD_MAGIC),"bad-magic"));
 puts("test_elfcheck: all tests passed");return 0;}
