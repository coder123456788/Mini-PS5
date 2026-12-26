#include "hwcompat.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* Pure-logic comparison of a supplied report against the documented
 * PS5 Slim spec; see hwcompat.h. No platform calls, no PS5
 * detection: the report is host-measured or unverified text, the
 * spec constants are documented-not-measured. */

static int is_unknown_value(const char *v){
 /* "unknown", "unknown (...)" and empty mean not measured. */
 while(*v&&isspace((unsigned char)*v)) v++;
 const char *word="unknown";
 size_t i=0;
 while(word[i]&&tolower((unsigned char)v[i])==(unsigned char)word[i]) i++;
 if(word[i]!='\0') return 0;
 return v[i]=='\0'||isspace((unsigned char)v[i])||v[i]=='(';
}
static int contains_ci(const char *haystack,const char *needle_lower){
 size_t n=strlen(needle_lower);
 if(n==0) return 0;
 for(const char *p=haystack;*p;p++){
  size_t i=0;
  while(i<n&&p[i]&&tolower((unsigned char)p[i])==
        (unsigned char)needle_lower[i]) i++;
  if(i==n) return 1;
 }
 return 0;
}
static int equals_ci(const char *a,const char *b_lower){
 size_t i=0;
 while(a[i]&&b_lower[i]&&
       tolower((unsigned char)a[i])==(unsigned char)b_lower[i]) i++;
 return a[i]=='\0'&&b_lower[i]=='\0';
}
static void copy_span(char *dst,size_t cap,const char *begin,const char *end){
 while(begin<end&&isspace((unsigned char)*begin)) begin++;
 while(end>begin&&isspace((unsigned char)end[-1])) end--;
 if(end-begin>=2&&((begin[0]=='"'&&end[-1]=='"')||
                   (begin[0]=='\''&&end[-1]=='\''))){ begin++; end--; }
 size_t n=(size_t)(end-begin);
 if(n>=cap) n=cap-1;
 memcpy(dst,begin,n); dst[n]='\0';
}
/* Leading integer in [begin,end); 1 on success. Trailing text such
 * as a unit is tolerated ("16384 MB"), a leading non-number is not. */
static int parse_ll_span(const char *begin,const char *end,long long *out){
 while(begin<end&&isspace((unsigned char)*begin)) begin++;
 if(begin>=end||!isdigit((unsigned char)*begin)) return 0;
 char tmp[32];
 size_t n=(size_t)(end-begin);
 if(n>=sizeof tmp) n=sizeof tmp-1;
 memcpy(tmp,begin,n); tmp[n]='\0';
 char *num_end=NULL;
 long long v=strtoll(tmp,&num_end,10);
 if(num_end==tmp||v<0) return 0;
 *out=v;
 return 1;
}
static int key_is(const char *begin,const char *end,const char *key_lower){
 while(begin<end&&isspace((unsigned char)*begin)) begin++;
 while(end>begin&&isspace((unsigned char)end[-1])) end--;
 size_t n=(size_t)(end-begin);
 if(strlen(key_lower)!=n) return 0;
 for(size_t i=0;i<n;i++)
  if(tolower((unsigned char)begin[i])!=(unsigned char)key_lower[i]) return 0;
 return 1;
}

static void set_text(char *dst,size_t cap,unsigned bit,
                     const char *vb,const char *end,hwcompat_report_t *out){
 char value[HOST_HWINFO_TEXT_MAX];
 copy_span(value,sizeof value,vb,end);
 if(value[0]=='\0'||is_unknown_value(value)){
  out->present&=~bit; /* explicitly not measured */
  if(cap>0) dst[0]='\0';
  return;
 }
 copy_span(dst,cap,value,value+strlen(value));
 out->present|=bit;
}
static void set_number(long long *dst,unsigned bit,
                       const char *vb,const char *end,hwcompat_report_t *out){
 char value[HOST_HWINFO_TEXT_MAX];
 copy_span(value,sizeof value,vb,end);
 long long v=0;
 if(is_unknown_value(value)||
    !parse_ll_span(value,value+strlen(value),&v)){
  out->present&=~bit;
  *dst=0;
  return;
 }
 *dst=v;
 out->present|=bit;
}

int hwcompat_parse_report(const char *text,hwcompat_report_t *out){
 if(!text||!*text||!out) return -1;
 memset(out,0,sizeof *out);
 const char *p=text;
 while(*p){
  const char *line=p;
  while(*p&&*p!='\n') p++;
  const char *end=p;
  if(*p=='\n') p++;
  if(end>line&&end[-1]=='\r') end--;
  const char *s=line;
  while(s<end&&isspace((unsigned char)*s)) s++;
  if(s>=end||*s=='#') continue; /* blank or comment */
  /* First ':' or '=' separates key and value. Values may contain
     further separators (e.g. "source: host-measured (...)"). */
  const char *sep=NULL;
  for(const char *q=s;q<end;q++)
   if(*q==':'||*q=='='){ sep=q; break; }
  if(!sep||sep==s){ out->malformed_lines++; continue; }
  const char *vb=sep+1;
  if(key_is(s,sep,"host_arch")||key_is(s,sep,"arch"))
   set_text(out->arch,sizeof out->arch,HWCOMPAT_HAS_ARCH,vb,end,out);
  else if(key_is(s,sep,"host_cpu")||key_is(s,sep,"cpu"))
   set_text(out->cpu,sizeof out->cpu,HWCOMPAT_HAS_CPU,vb,end,out);
  else if(key_is(s,sep,"gpu"))
   set_text(out->gpu,sizeof out->gpu,HWCOMPAT_HAS_GPU,vb,end,out);
  else if(key_is(s,sep,"firmware"))
   set_text(out->firmware,sizeof out->firmware,HWCOMPAT_HAS_FIRMWARE,
            vb,end,out);
  else if(key_is(s,sep,"source"))
   set_text(out->source,sizeof out->source,HWCOMPAT_HAS_SOURCE,vb,end,out);
  else if(key_is(s,sep,"cpu_cores")||key_is(s,sep,"host_cpu_cores"))
   set_number(&out->cpu_cores,HWCOMPAT_HAS_CPU_CORES,vb,end,out);
  else if(key_is(s,sep,"host_cpu_logical")||key_is(s,sep,"cpu_logical")||
          key_is(s,sep,"cpu_threads"))
   set_number(&out->cpu_threads,HWCOMPAT_HAS_CPU_THREADS,vb,end,out);
  else if(key_is(s,sep,"host_ram_total_mb")||key_is(s,sep,"ram_mb"))
   set_number(&out->ram_mb,HWCOMPAT_HAS_RAM,vb,end,out);
  else if(key_is(s,sep,"storage_gb"))
   set_number(&out->storage_gb,HWCOMPAT_HAS_STORAGE,vb,end,out);
  else if(key_is(s,sep,"model")||key_is(s,sep,"host_os")||
          key_is(s,sep,"host_os_version")||
          key_is(s,sep,"host_ram_available_mb")||
          key_is(s,sep,"host_class")){
   /* Recognised report lines that carry no documented-spec field
      to compare against; not unknown, not malformed. */
  }else out->unknown_keys++;
 }
 /* A lone source line is not a hardware report. */
 if((out->present&~(unsigned)HWCOMPAT_HAS_SOURCE)==0) return -1;
 return 0;
}

static hwcompat_field_status_t num_status(int present,long long value,
                                          long long documented,
                                          long long tolerance){
 if(!present) return HWCOMPAT_FIELD_UNKNOWN;
 long long diff=value>documented?value-documented:documented-value;
 return diff<=tolerance?HWCOMPAT_FIELD_MATCH:HWCOMPAT_FIELD_MISMATCH;
}

int hwcompat_compare(const hwcompat_report_t *report,int strict,
                     hwcompat_result_t *result){
 if(!report||!result) return -1;
 memset(result,0,sizeof *result);
 /* arch: AMD64/x64 are the same architecture under other names. */
 if(!(report->present&HWCOMPAT_HAS_ARCH))
  result->arch=HWCOMPAT_FIELD_UNKNOWN;
 else if(equals_ci(report->arch,"x86_64")||equals_ci(report->arch,"amd64")||
         equals_ci(report->arch,"x64"))
  result->arch=HWCOMPAT_FIELD_MATCH;
 else result->arch=HWCOMPAT_FIELD_MISMATCH;
 /* cpu/gpu strings: marker match against the documented part.
    A match is a string similarity only, never PS5 detection. */
 if(!(report->present&HWCOMPAT_HAS_CPU))
  result->cpu=HWCOMPAT_FIELD_UNKNOWN;
 else if(contains_ci(report->cpu,"oberon")&&
         contains_ci(report->cpu,"zen 2"))
  result->cpu=HWCOMPAT_FIELD_MATCH;
 else result->cpu=HWCOMPAT_FIELD_MISMATCH;
 result->cpu_cores=num_status(
  (report->present&HWCOMPAT_HAS_CPU_CORES)!=0,report->cpu_cores,
  HWCOMPAT_PS5_CPU_CORES,0);
 result->cpu_threads=num_status(
  (report->present&HWCOMPAT_HAS_CPU_THREADS)!=0,report->cpu_threads,
  HWCOMPAT_PS5_CPU_THREADS,0);
 result->ram=num_status((report->present&HWCOMPAT_HAS_RAM)!=0,
  report->ram_mb,HWCOMPAT_PS5_RAM_MB,HWCOMPAT_RAM_TOLERANCE_MB);
 result->storage=num_status((report->present&HWCOMPAT_HAS_STORAGE)!=0,
  report->storage_gb,HWCOMPAT_PS5_STORAGE_GB,
  HWCOMPAT_STORAGE_TOLERANCE_GB);
 if(!(report->present&HWCOMPAT_HAS_GPU))
  result->gpu=HWCOMPAT_FIELD_UNKNOWN;
 else if(contains_ci(report->gpu,"rdna 2")&&
         contains_ci(report->gpu,"36 cu"))
  result->gpu=HWCOMPAT_FIELD_MATCH;
 else result->gpu=HWCOMPAT_FIELD_MISMATCH;
 if(!(report->present&HWCOMPAT_HAS_FIRMWARE)){
  result->firmware=HWCOMPAT_FIELD_UNKNOWN;
 }else{
  int major=0,minor=0; char extra=0;
  if(sscanf(report->firmware,"%d.%d%c",&major,&minor,&extra)>=2&&
     major==HWCOMPAT_PS5_FIRMWARE_MAJOR&&
     minor==HWCOMPAT_PS5_FIRMWARE_MINOR)
   result->firmware=HWCOMPAT_FIELD_MATCH;
  else result->firmware=HWCOMPAT_FIELD_MISMATCH;
 }
 const hwcompat_field_status_t fields[]={
  result->arch,result->cpu,result->cpu_cores,result->cpu_threads,
  result->ram,result->storage,result->gpu,result->firmware};
 for(size_t i=0;i<sizeof fields/sizeof fields[0];i++){
  if(fields[i]==HWCOMPAT_FIELD_MATCH) result->match_count++;
  else if(fields[i]==HWCOMPAT_FIELD_MISMATCH) result->mismatch_count++;
  else result->unknown_count++;
 }
 if(result->mismatch_count>0) return 1;
 if(strict&&result->unknown_count>0) return 1;
 return 0;
}

const char *hwcompat_field_status_name(hwcompat_field_status_t status){
 switch(status){
 case HWCOMPAT_FIELD_MATCH: return "match";
 case HWCOMPAT_FIELD_MISMATCH: return "MISMATCH";
 case HWCOMPAT_FIELD_UNKNOWN: default: return "unknown";
 }
}

/* Append formatted text; returns -1 when it would not fit. */
static int appendf(char *buf,size_t cap,size_t *used,const char *fmt,...){
 if(*used>=cap) return -1;
 va_list ap;
 va_start(ap,fmt);
 int n=vsnprintf(buf+*used,cap-*used,fmt,ap);
 va_end(ap);
 if(n<0||(size_t)n>=cap-*used) return -1;
 *used+=(size_t)n;
 return 0;
}
static const char *or_unknown(const char *s,int present){
 return present&&s[0]?s:"unknown";
}
static void num_text(char *dst,size_t cap,int present,long long value){
 if(present) snprintf(dst,cap,"%lld",value);
 else snprintf(dst,cap,"unknown");
}

int hwcompat_format_result(const hwcompat_report_t *report,
                           const hwcompat_result_t *result,
                           char *buf,size_t buf_size){
 if(!report||!result||!buf||buf_size==0) return -1;
 hwinfo_t doc;
 hwinfo_ps5_slim_documented(&doc); /* documented-not-measured */
 char cores[32],threads[32],ram[32],storage[32];
 num_text(cores,sizeof cores,
  (report->present&HWCOMPAT_HAS_CPU_CORES)!=0,report->cpu_cores);
 num_text(threads,sizeof threads,
  (report->present&HWCOMPAT_HAS_CPU_THREADS)!=0,report->cpu_threads);
 num_text(ram,sizeof ram,
  (report->present&HWCOMPAT_HAS_RAM)!=0,report->ram_mb);
 num_text(storage,sizeof storage,
  (report->present&HWCOMPAT_HAS_STORAGE)!=0,report->storage_gb);
 size_t used=0;
 buf[0]='\0';
 if(appendf(buf,buf_size,&used,
  "hardware compat check: report vs documented PS5 Slim spec\n"
  "report source: %s\n"
  "documented spec source: documented-not-measured (%s)\n",
  (report->present&HWCOMPAT_HAS_SOURCE)?report->source:
   "not stated in report (unverified text)",
  doc.model)!=0) return -1;
 if(appendf(buf,buf_size,&used,"arch: report=%s documented=%s %s\n",
  or_unknown(report->arch,(report->present&HWCOMPAT_HAS_ARCH)!=0),
  HWCOMPAT_PS5_ARCH,hwcompat_field_status_name(result->arch))!=0)
  return -1;
 if(appendf(buf,buf_size,&used,"cpu: report=%s documented=%s %s\n",
  or_unknown(report->cpu,(report->present&HWCOMPAT_HAS_CPU)!=0),
  doc.cpu,hwcompat_field_status_name(result->cpu))!=0) return -1;
 if(appendf(buf,buf_size,&used,"cpu_cores: report=%s documented=%d %s\n",
  cores,HWCOMPAT_PS5_CPU_CORES,
  hwcompat_field_status_name(result->cpu_cores))!=0) return -1;
 if(appendf(buf,buf_size,&used,
  "cpu_threads: report=%s documented=%d %s\n",
  threads,HWCOMPAT_PS5_CPU_THREADS,
  hwcompat_field_status_name(result->cpu_threads))!=0) return -1;
 if(appendf(buf,buf_size,&used,
  "ram_mb: report=%s documented=%lld (+/-%lld) %s\n",
  ram,HWCOMPAT_PS5_RAM_MB,HWCOMPAT_RAM_TOLERANCE_MB,
  hwcompat_field_status_name(result->ram))!=0) return -1;
 if(appendf(buf,buf_size,&used,
  "storage_gb: report=%s documented=%lld (+/-%lld) %s\n",
  storage,HWCOMPAT_PS5_STORAGE_GB,HWCOMPAT_STORAGE_TOLERANCE_GB,
  hwcompat_field_status_name(result->storage))!=0) return -1;
 if(appendf(buf,buf_size,&used,"gpu: report=%s documented=%s %s\n",
  or_unknown(report->gpu,(report->present&HWCOMPAT_HAS_GPU)!=0),
  doc.gpu,hwcompat_field_status_name(result->gpu))!=0) return -1;
 if(appendf(buf,buf_size,&used,
  "firmware: report=%s documented=%d.%02d (preserved target, "
  "never update) %s\n",
  or_unknown(report->firmware,(report->present&HWCOMPAT_HAS_FIRMWARE)!=0),
  HWCOMPAT_PS5_FIRMWARE_MAJOR,HWCOMPAT_PS5_FIRMWARE_MINOR,
  hwcompat_field_status_name(result->firmware))!=0) return -1;
 if(appendf(buf,buf_size,&used,
  "summary: %d match, %d MISMATCH, %d unknown "
  "(%d unknown keys, %d malformed lines ignored)\n"
  "note: matching the documented spec is not PS5 detection, and a "
  "mismatch only means this report differs from the documented "
  "spec; the report is host-measured or unverified text, never "
  "measured from a PS5.\n",
  result->match_count,result->mismatch_count,result->unknown_count,
  report->unknown_keys,report->malformed_lines)!=0) return -1;
 return (int)used;
}
