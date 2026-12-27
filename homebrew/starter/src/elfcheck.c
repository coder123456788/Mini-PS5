#include "elfcheck.h"
#include <stdio.h>
#include <string.h>
static uint16_t rd16(const uint8_t*p){return (uint16_t)(p[0]|(p[1]<<8));}
static uint32_t rd32(const uint8_t*p){return (uint32_t)p[0]|((uint32_t)p[1]<<8)|((uint32_t)p[2]<<16)|((uint32_t)p[3]<<24);}
static uint64_t rd64(const uint8_t*p){uint64_t v=0;for(int i=7;i>=0;i--)v=(v<<8)|p[i];return v;}
static int add_overflows(uint64_t a,uint64_t b){return b>UINT64_MAX-a;}
int elfcheck_validate(const uint8_t*d,size_t size,elfcheck_report_t*r){
 elfcheck_report_t local; if(!r)r=&local; memset(r,0,sizeof *r);
 if(!d||size<64){r->issues|=ELFCHECK_ISSUE_TOO_SMALL;goto done;}
 if(memcmp(d,"\x7f""ELF",4))r->issues|=ELFCHECK_ISSUE_BAD_MAGIC;
 if(d[4]!=2)r->issues|=ELFCHECK_ISSUE_NOT_64;
 if(d[5]!=1)r->issues|=ELFCHECK_ISSUE_NOT_LE;
 if(d[6]!=1||rd32(d+20)!=1)r->issues|=ELFCHECK_ISSUE_BAD_VERSION;
 r->type=rd16(d+16); r->machine=rd16(d+18); r->entry=rd64(d+24);
 if(r->machine!=62)r->issues|=ELFCHECK_ISSUE_BAD_MACHINE;
 if(r->type!=2&&r->type!=3)r->issues|=ELFCHECK_ISSUE_BAD_TYPE;
 uint64_t phoff=rd64(d+32); uint16_t ehsize=rd16(d+52),phentsize=rd16(d+54);
 r->phnum=rd16(d+56);
 if(ehsize<64||phentsize<56||r->phnum==0||r->phnum>1024||
    add_overflows(phoff,(uint64_t)r->phnum*phentsize)||
    phoff+(uint64_t)r->phnum*phentsize>size){r->issues|=ELFCHECK_ISSUE_BAD_PHDR;goto done;}
 uint64_t ranges[64][2]; unsigned nr=0; int entry_ok=0;
 for(unsigned i=0;i<r->phnum;i++){
  const uint8_t*p=d+phoff+(uint64_t)i*phentsize;
  uint32_t type=rd32(p),flags=rd32(p+4);
  uint64_t off=rd64(p+8),va=rd64(p+16),filesz=rd64(p+32),memsz=rd64(p+40),align=rd64(p+48);
  if(type==4){ /* PT_NOTE: scan for GNU build-id (type 3, name GNU) */
   if(!add_overflows(off,filesz)&&off+filesz<=size){
    uint64_t q=off,end=off+filesz;
    while(q+12<=end){uint32_t ns=rd32(d+q),ds=rd32(d+q+4),nt=rd32(d+q+8);
     uint64_t adv=12+((ns+3u)&~3u)+((ds+3u)&~3u); if(adv==0||q+adv>end)break;
     if(nt==3&&ns>=4&&!memcmp(d+q+12,"GNU",4))r->has_build_id=1;
     q+=adv;}
   } continue;
  }
  if(type!=1)continue;
  r->load_segments++; r->load_bytes+=filesz;
  if(flags&1)r->exec_segments++;
  if((flags&3)==3)r->issues|=ELFCHECK_ISSUE_WX_SEGMENT;
  if(add_overflows(off,filesz)||off+filesz>size||filesz>memsz)
   r->issues|=ELFCHECK_ISSUE_SEGMENT_OOB;
  if(align>1&&((align&(align-1))||(va%align)!=(off%align)))
   r->issues|=ELFCHECK_ISSUE_BAD_ALIGN;
  if(nr==0||va<r->min_vaddr)r->min_vaddr=va;
  if(!add_overflows(va,memsz)&&va+memsz>r->max_vaddr)r->max_vaddr=va+memsz;
  if((flags&1)&&r->entry>=va&&r->entry<va+memsz)entry_ok=1;
  if(nr<64){for(unsigned j=0;j<nr;j++)
    if(va<ranges[j][1]&&ranges[j][0]<va+memsz)r->issues|=ELFCHECK_ISSUE_OVERLAP;
   ranges[nr][0]=va;ranges[nr][1]=va+memsz;nr++;}
 }
 if(!r->load_segments)r->issues|=ELFCHECK_ISSUE_NO_LOAD;
 if(r->load_segments&&!entry_ok)r->issues|=ELFCHECK_ISSUE_ENTRY_OUTSIDE;
 if(r->has_build_id)r->issues|=ELFCHECK_ISSUE_BUILD_ID;
done:
 for(unsigned i=0;i<32;i++)if(r->issues&(1u<<i)){
  if((1u<<i)&ELFCHECK_WARNING_MASK)r->warning_count++;else r->error_count++;}
 return r->error_count?1:0;
}
const char *elfcheck_issue_name(unsigned b){
 switch(b){
 case ELFCHECK_ISSUE_TOO_SMALL:return "too-small";
 case ELFCHECK_ISSUE_BAD_MAGIC:return "bad-magic";
 case ELFCHECK_ISSUE_NOT_64:return "not-elf64";
 case ELFCHECK_ISSUE_NOT_LE:return "not-little-endian";
 case ELFCHECK_ISSUE_BAD_VERSION:return "bad-version";
 case ELFCHECK_ISSUE_BAD_MACHINE:return "bad-machine";
 case ELFCHECK_ISSUE_BAD_TYPE:return "bad-type";
 case ELFCHECK_ISSUE_BAD_PHDR:return "bad-program-headers";
 case ELFCHECK_ISSUE_SEGMENT_OOB:return "segment-out-of-bounds";
 case ELFCHECK_ISSUE_BAD_ALIGN:return "bad-alignment";
 case ELFCHECK_ISSUE_ENTRY_OUTSIDE:return "entry-outside-exec-segment";
 case ELFCHECK_ISSUE_NO_LOAD:return "no-load-segments";
 case ELFCHECK_ISSUE_OVERLAP:return "overlapping-load-segments";
 case ELFCHECK_ISSUE_BUILD_ID:return "build-id-present";
 case ELFCHECK_ISSUE_WX_SEGMENT:return "writable-exec-segment";
 default:return "unknown";}}
int elfcheck_format_report(const elfcheck_report_t*r,char*buf,size_t n){
 if(!r||!buf||n<32)return -1;
 int w=snprintf(buf,n,"elfcheck: %s type=%u machine=%u entry=0x%llx loads=%u exec=%u load_bytes=%llu build_id=%s errors=%d warnings=%d",
  r->error_count?"FAIL":"ok",r->type,r->machine,(unsigned long long)r->entry,
  r->load_segments,r->exec_segments,(unsigned long long)r->load_bytes,
  r->has_build_id?"yes":"no",r->error_count,r->warning_count);
 return (w<0||(size_t)w>=n)?-1:w;}
