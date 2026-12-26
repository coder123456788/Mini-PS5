#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
#include "hwinfo.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <sys/utsname.h>
#include <unistd.h>
#endif

void hwinfo_ps5_slim_documented(hwinfo_t *i){
 if(!i) return;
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

/* ---- shared helpers ---- */
static void copy_text(char *dst,size_t cap,const char *src){
 if(!dst||cap==0) return;
 if(!src) src="unknown";
 size_t n=strlen(src); if(n>=cap) n=cap-1;
 memcpy(dst,src,n); dst[n]='\0';
}
/* Copy [begin,end) trimmed of whitespace and one pair of quotes. */
static int copy_span(char *dst,size_t cap,const char *begin,const char *end){
 while(begin<end&&isspace((unsigned char)*begin)) begin++;
 while(end>begin&&isspace((unsigned char)end[-1])) end--;
 if(end-begin>=2&&((begin[0]=='"'&&end[-1]=='"')||(begin[0]=='\''&&end[-1]=='\''))){
  begin++; end--;
 }
 if(begin>=end) return -1;
 if(dst&&cap>0){
  size_t n=(size_t)(end-begin); if(n>=cap) n=cap-1;
  memcpy(dst,begin,n); dst[n]='\0';
 }
 return 0;
}
/* Iterate lines; cb returns non-zero to stop early. */
typedef int (*line_cb)(const char *line,const char *end,void *user);
static void for_each_line(const char *text,line_cb cb,void *user){
 const char *p=text;
 while(*p){
  const char *line=p;
  while(*p&&*p!='\n') p++;
  const char *end=p;
  if(*p=='\n') p++;
  if(end>line&&end[-1]=='\r') end--;
  if(cb(line,end,user)) return;
 }
}
/* If line is "key<ws>: value" or "key=value" (sep given), return value span. */
static int split_key_value(const char *line,const char *end,char sep,
                           const char **key_end,const char **val_begin){
 const char *s=line;
 while(s<end&&isspace((unsigned char)*s)) s++;
 for(const char *q=s;q<end;q++){
  if(*q==sep){
   const char *ke=q;
   while(ke>s&&isspace((unsigned char)ke[-1])) ke--;
   *key_end=ke; *val_begin=q+1;
   /* key span is [s,ke); caller compares via key_equals */
   (void)s;
   return 1;
  }
 }
 return 0;
}
static int key_equals(const char *line,const char *key_end,const char *key){
 const char *s=line;
 while(s<key_end&&isspace((unsigned char)*s)) s++;
 size_t n=(size_t)(key_end-s);
 return strlen(key)==n&&memcmp(s,key,n)==0;
}

/* ---- host classification (pure, no platform calls) ---- */
/* Case-insensitive substring search; needle must be lowercase ASCII.
   Written out instead of strcasestr(), which is not portable C11
   and does not exist on Windows. */
static int contains_ci(const char *haystack,const char *needle){
 size_t n=strlen(needle);
 if(n==0) return 0;
 for(const char *p=haystack;*p;p++){
  size_t i=0;
  while(i<n&&p[i]&&tolower((unsigned char)p[i])==(unsigned char)needle[i]) i++;
  if(i==n) return 1;
 }
 return 0;
}
static int equals_ci(const char *a,const char *b_lower){
 size_t i=0;
 while(a[i]&&b_lower[i]&&tolower((unsigned char)a[i])==(unsigned char)b_lower[i]) i++;
 return a[i]=='\0'&&b_lower[i]=='\0';
}
hwinfo_host_class_t hwinfo_classify_host_cpu(const char *cpu_model){
 if(!cpu_model) return HWINFO_HOST_UNKNOWN;
 /* Skip leading whitespace; empty or the query layer's "unknown"
    placeholder means nothing was measured, so do not guess. */
 while(*cpu_model&&isspace((unsigned char)*cpu_model)) cpu_model++;
 if(!*cpu_model||equals_ci(cpu_model,"unknown")) return HWINFO_HOST_UNKNOWN;
 /* PS4 APU identifiers as they appear in host-measured strings:
    "AMD LVP2C-A0" measured under PS4 Linux, plus the Liverpool
    (original/Slim APU) and Belize (Slim revision) codenames.
    "belize" also matches "Belize2". Generic AMD/Intel parts
    (Ryzen, Core, ...) contain none of these markers. */
 static const char *const ps4_markers[]={"lvp2c-a0","liverpool","belize"};
 for(size_t i=0;i<sizeof ps4_markers/sizeof ps4_markers[0];i++)
  if(contains_ci(cpu_model,ps4_markers[i])) return HWINFO_HOST_PS4_LINUX;
 return HWINFO_HOST_GENERIC;
}
hwinfo_host_class_t hwinfo_classify_host(const host_hwinfo_t *info){
 if(!info) return HWINFO_HOST_UNKNOWN;
 return hwinfo_classify_host_cpu(info->cpu_model);
}
const char *hwinfo_host_class_name(hwinfo_host_class_t cls){
 switch(cls){
  case HWINFO_HOST_PS4_LINUX: return "ps4-linux (host-measured)";
  case HWINFO_HOST_GENERIC: return "generic (host-measured)";
  case HWINFO_HOST_UNKNOWN: default: return "unknown (host-measured)";
 }
}

/* ---- parsers ---- */
struct cpuinfo_ctx{ char *model; size_t model_size; int count; int have_model; };
static int cpuinfo_line(const char *line,const char *end,void *user){
 struct cpuinfo_ctx *c=(struct cpuinfo_ctx*)user;
 const char *ke,*vb;
 if(!split_key_value(line,end,':',&ke,&vb)) return 0;
 if(key_equals(line,ke,"processor")) c->count++;
 else if(!c->have_model&&key_equals(line,ke,"model name")){
  if(copy_span(c->model,c->model_size,vb,end)==0) c->have_model=1;
 }
 return 0;
}
int hwinfo_parse_cpuinfo(const char *text,char *model,size_t model_size,int *logical){
 if(!text||!*text) return -1;
 struct cpuinfo_ctx c={model,model_size,0,0};
 for_each_line(text,cpuinfo_line,&c);
 if(logical) *logical=c.count;
 if(!c.have_model&&c.count==0) return -1;
 return 0;
}
struct meminfo_ctx{ long long total_kb; long long avail_kb; };
static int meminfo_line(const char *line,const char *end,void *user){
 struct meminfo_ctx *c=(struct meminfo_ctx*)user;
 const char *ke,*vb;
 if(!split_key_value(line,end,':',&ke,&vb)) return 0;
 int is_total=key_equals(line,ke,"MemTotal");
 int is_avail=key_equals(line,ke,"MemAvailable");
 if(!is_total&&!is_avail) return 0;
 char *num_end=NULL;
 long long kb=strtoll(vb,&num_end,10);
 if(num_end==vb||kb<0) return 0;
 if(is_total) c->total_kb=kb; else c->avail_kb=kb;
 return 0;
}
int hwinfo_parse_meminfo(const char *text,long long *total_mb,long long *available_mb){
 if(!text||!*text) return -1;
 struct meminfo_ctx c={-1,-1};
 for_each_line(text,meminfo_line,&c);
 if(total_mb) *total_mb=c.total_kb>=0?c.total_kb/1024:0;
 if(available_mb) *available_mb=c.avail_kb>=0?c.avail_kb/1024:0;
 if(c.total_kb<0&&c.avail_kb<0) return -1;
 return 0;
}
struct osrel_ctx{
 char *name; size_t name_size; char *version; size_t version_size;
 char pretty[HOST_HWINFO_TEXT_MAX]; char version_long[HOST_HWINFO_TEXT_MAX];
 int have_name; int have_version;
};
static int osrel_line(const char *line,const char *end,void *user){
 struct osrel_ctx *c=(struct osrel_ctx*)user;
 const char *ke,*vb;
 if(!split_key_value(line,end,'=',&ke,&vb)) return 0;
 if(key_equals(line,ke,"NAME")){
  if(copy_span(c->name,c->name_size,vb,end)==0) c->have_name=1;
 }else if(key_equals(line,ke,"PRETTY_NAME")){
  copy_span(c->pretty,sizeof c->pretty,vb,end);
 }else if(key_equals(line,ke,"VERSION_ID")){
  if(copy_span(c->version,c->version_size,vb,end)==0) c->have_version=1;
 }else if(key_equals(line,ke,"VERSION")){
  copy_span(c->version_long,sizeof c->version_long,vb,end);
 }
 return 0;
}
int hwinfo_parse_os_release(const char *text,char *name,size_t name_size,
                            char *version,size_t version_size){
 if(!text||!*text) return -1;
 struct osrel_ctx c;
 memset(&c,0,sizeof c);
 c.name=name; c.name_size=name_size; c.version=version; c.version_size=version_size;
 for_each_line(text,osrel_line,&c);
 if(!c.have_name&&c.pretty[0]){
  copy_text(name,name_size,c.pretty); c.have_name=1;
 }
 if(!c.have_version&&c.version_long[0]){
  copy_text(version,version_size,c.version_long); c.have_version=1;
 }
 if(!c.have_name&&!c.have_version) return -1;
 return 0;
}

/* ---- host query ---- */
static void host_init_unknown(host_hwinfo_t *o){
 memset(o,0,sizeof *o);
 copy_text(o->os_name,sizeof o->os_name,"unknown");
 copy_text(o->os_version,sizeof o->os_version,"unknown");
 copy_text(o->arch,sizeof o->arch,"unknown");
 copy_text(o->cpu_model,sizeof o->cpu_model,"unknown");
}
#if !defined(_WIN32)
/* Read a small text file whole; NULL on failure. Caller frees. */
static char *read_text_file(const char *path,size_t cap){
 FILE *fp=fopen(path,"r");
 if(!fp) return NULL;
 char *buf=(char*)malloc(cap+1);
 if(!buf){ fclose(fp); return NULL; }
 size_t n=fread(buf,1,cap,fp);
 int err=ferror(fp);
 fclose(fp);
 if(err&&n==0){ free(buf); return NULL; }
 buf[n]='\0';
 return buf;
}
#endif

#if defined(_WIN32)
/* Documented ntdll version query; GetVersionEx lies without a manifest. */
typedef struct {
 ULONG dwOSVersionInfoSize;
 ULONG dwMajorVersion;
 ULONG dwMinorVersion;
 ULONG dwBuildNumber;
 ULONG dwPlatformId;
 WCHAR szCSDVersion[128];
} rtl_osversioninfow_t;
typedef LONG (WINAPI *rtl_get_version_fn)(rtl_osversioninfow_t*);
int hwinfo_host_query(host_hwinfo_t *out){
 if(!out) return -1;
 host_init_unknown(out);
 copy_text(out->os_name,sizeof out->os_name,"Windows");
 SYSTEM_INFO si;
 memset(&si,0,sizeof si);
 GetNativeSystemInfo(&si);
 if(si.dwNumberOfProcessors>0) out->cpu_logical=(int)si.dwNumberOfProcessors;
 const char *arch="unknown";
 switch(si.wProcessorArchitecture){
  case PROCESSOR_ARCHITECTURE_AMD64: arch="AMD64"; break;
  case PROCESSOR_ARCHITECTURE_ARM64: arch="ARM64"; break;
  case PROCESSOR_ARCHITECTURE_ARM: arch="ARM"; break;
  case PROCESSOR_ARCHITECTURE_INTEL: arch="x86"; break;
  case PROCESSOR_ARCHITECTURE_IA64: arch="IA64"; break;
  default: break;
 }
 copy_text(out->arch,sizeof out->arch,arch);
 MEMORYSTATUSEX mem;
 memset(&mem,0,sizeof mem);
 mem.dwLength=sizeof mem;
 if(GlobalMemoryStatusEx(&mem)){
  out->ram_total_mb=(long long)(mem.ullTotalPhys/(1024ULL*1024ULL));
  out->ram_available_mb=(long long)(mem.ullAvailPhys/(1024ULL*1024ULL));
 }
 const char *cpu=getenv("PROCESSOR_IDENTIFIER");
 if(cpu&&*cpu) copy_text(out->cpu_model,sizeof out->cpu_model,cpu);
 HMODULE ntdll=GetModuleHandleA("ntdll.dll");
 if(ntdll){
  /* FARPROC to function pointer: the documented GetProcAddress idiom. */
  rtl_get_version_fn fn=(rtl_get_version_fn)(void*)GetProcAddress(ntdll,"RtlGetVersion");
  if(fn){
   rtl_osversioninfow_t v;
   memset(&v,0,sizeof v);
   v.dwOSVersionInfoSize=sizeof v;
   if(fn(&v)==0){
    snprintf(out->os_version,sizeof out->os_version,"%lu.%lu build %lu",
             (unsigned long)v.dwMajorVersion,(unsigned long)v.dwMinorVersion,
             (unsigned long)v.dwBuildNumber);
   }
  }
 }
 return 0;
}
#else
int hwinfo_host_query(host_hwinfo_t *out){
 if(!out) return -1;
 host_init_unknown(out);
 int identified=0;
 struct utsname un;
 if(uname(&un)==0){
  if(un.sysname[0]){ copy_text(out->os_name,sizeof out->os_name,un.sysname); identified=1; }
  if(un.release[0]) copy_text(out->os_version,sizeof out->os_version,un.release);
  if(un.machine[0]){ copy_text(out->arch,sizeof out->arch,un.machine); identified=1; }
 }
 long ncpu=sysconf(_SC_NPROCESSORS_ONLN);
 if(ncpu>0) out->cpu_logical=(int)ncpu;
 long pages=sysconf(_SC_PHYS_PAGES);
 long page_size=sysconf(_SC_PAGESIZE);
 if(pages>0&&page_size>0)
  out->ram_total_mb=(long long)pages*(long long)page_size/(1024LL*1024LL);
#if defined(__linux__)
 char *cpuinfo=read_text_file("/proc/cpuinfo",256*1024);
 if(cpuinfo){
  char model[HOST_HWINFO_TEXT_MAX]; int logical=0;
  model[0]='\0';
  if(hwinfo_parse_cpuinfo(cpuinfo,model,sizeof model,&logical)==0){
   if(model[0]) copy_text(out->cpu_model,sizeof out->cpu_model,model);
   if(logical>0&&out->cpu_logical==0) out->cpu_logical=logical;
  }
  free(cpuinfo);
 }
 char *meminfo=read_text_file("/proc/meminfo",64*1024);
 if(meminfo){
  long long total=0,avail=0;
  if(hwinfo_parse_meminfo(meminfo,&total,&avail)==0){
   if(total>0) out->ram_total_mb=total;
   if(avail>0) out->ram_available_mb=avail;
  }
  free(meminfo);
 }
 char *osrel=read_text_file("/etc/os-release",64*1024);
 if(osrel){
  char name[64]; char version[HOST_HWINFO_TEXT_MAX];
  name[0]='\0'; version[0]='\0';
  if(hwinfo_parse_os_release(osrel,name,sizeof name,version,sizeof version)==0){
   /* Keep the kernel release too: "24.04 (kernel 6.8.0-...)". */
   if(name[0]){ copy_text(out->os_name,sizeof out->os_name,name); identified=1; }
   if(version[0]){
    char combined[HOST_HWINFO_TEXT_MAX];
    if(strcmp(out->os_version,"unknown")!=0)
     snprintf(combined,sizeof combined,"%.48s (kernel %.64s)",version,out->os_version);
    else
     snprintf(combined,sizeof combined,"%s",version);
    copy_text(out->os_version,sizeof out->os_version,combined);
   }
  }
  free(osrel);
 }
#endif
 return identified?0:-1;
}
#endif

int hwinfo_host_format_report(const host_hwinfo_t *i,char *buf,size_t n){
 if(!i||!buf||n==0) return -1;
 char cpu_logical[32],ram_total[32],ram_avail[32];
 if(i->cpu_logical>0) snprintf(cpu_logical,sizeof cpu_logical,"%d",i->cpu_logical);
 else snprintf(cpu_logical,sizeof cpu_logical,"unknown");
 if(i->ram_total_mb>0) snprintf(ram_total,sizeof ram_total,"%lld",i->ram_total_mb);
 else snprintf(ram_total,sizeof ram_total,"unknown");
 if(i->ram_available_mb>0) snprintf(ram_avail,sizeof ram_avail,"%lld",i->ram_available_mb);
 else snprintf(ram_avail,sizeof ram_avail,"unknown");
 int w=snprintf(buf,n,
  "host_os: %s\n"
  "host_os_version: %s\n"
  "host_arch: %s\n"
  "host_cpu: %s\n"
  "host_cpu_logical: %s\n"
  "host_ram_total_mb: %s\n"
  "host_ram_available_mb: %s\n"
  "host_class: %s\n"
  "source: host-measured (measured on this host, not a PS5)\n",
  i->os_name[0]?i->os_name:"unknown",
  i->os_version[0]?i->os_version:"unknown",
  i->arch[0]?i->arch:"unknown",
  i->cpu_model[0]?i->cpu_model:"unknown",
  cpu_logical,ram_total,ram_avail,
  hwinfo_host_class_name(hwinfo_classify_host(i)));
 if(w<0||(size_t)w>=n) return -1;
 return w;
}
