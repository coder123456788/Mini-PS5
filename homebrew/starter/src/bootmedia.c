#include "bootmedia.h"
#include <stdio.h>
#include <string.h>

/* Pure-logic boot-media checker; see bootmedia.h. No platform or
 * filesystem calls: the listing is supplied by the caller. */

static int is_space(char c){
 return c==' '||c=='\t'||c=='\n'||c=='\r'||c=='\v'||c=='\f';
}
static char lower_of(char c){
 return (c>='A'&&c<='Z')?(char)(c-'A'+'a'):c;
}
/* Case-insensitive equality (ASCII only; FAT32 names here are ASCII). */
static int name_equal_ci(const char *a,const char *b){
 while(*a&&*b){
  if(lower_of(*a)!=lower_of(*b)) return 0;
  a++; b++;
 }
 return *a=='\0'&&*b=='\0';
}
/* Final path component, accepting '/' and '\\' separators. */
static const char *base_name(const char *name){
 const char *base=name;
 for(const char *p=name;*p;p++)
  if(*p=='/'||*p=='\\') base=p+1;
 return base;
}

int bootmedia_parse_vram(const char *text,unsigned long long *out){
 if(!text||!out) return -1;
 const char *p=text;
 while(is_space(*p)) p++;
 int base=10;
 if(p[0]=='0'&&(p[1]=='x'||p[1]=='X')){ base=16; p+=2; }
 if(!*p) return -1;
 unsigned long long value=0;
 int digits=0;
 for(;*p;p++){
  int digit;
  if(*p>='0'&&*p<='9') digit=*p-'0';
  else if(base==16&&*p>='a'&&*p<='f') digit=*p-'a'+10;
  else if(base==16&&*p>='A'&&*p<='F') digit=*p-'A'+10;
  else break;
  if(digit>=base) return -1;
  if(value>(~0ULL-(unsigned long long)digit)/(unsigned long long)base)
   return -1; /* overflow */
  value=value*(unsigned long long)base+(unsigned long long)digit;
  digits++;
 }
 if(digits==0) return -1;
 while(is_space(*p)) p++;
 if(*p!='\0') return -1; /* trailing garbage */
 *out=value;
 return 0;
}

int bootmedia_parse_cmdline(const char *text,char *root_label,
                            size_t root_label_size,int *token_count){
 if(root_label&&root_label_size>0) root_label[0]='\0';
 if(token_count) *token_count=0;
 if(!text) return -1;
 size_t len=strlen(text);
 if(len==0||len>BOOTMEDIA_CMDLINE_MAX_CHARS) return -1;
 int tokens=0, have_root=0;
 const char *p=text;
 while(*p){
  if(is_space(*p)){ p++; continue; }
  const char *start=p;
  while(*p&&!is_space(*p)){
   unsigned char c=(unsigned char)*p;
   if(c<0x20||c==0x7f) return -1; /* control character */
   p++;
  }
  tokens++;
  size_t tok_len=(size_t)(p-start);
  if(tok_len>5&&memcmp(start,"root=",5)==0){
   have_root=1; /* last root= wins, as in the kernel */
   if(root_label&&root_label_size>0){
    root_label[0]='\0';
    if(tok_len>11&&memcmp(start+5,"LABEL=",6)==0){
     size_t label_len=tok_len-11;
     if(label_len>=root_label_size) label_len=root_label_size-1;
     memcpy(root_label,start+11,label_len);
     root_label[label_len]='\0';
    }
   }
  }
 }
 if(tokens==0) return -1; /* whitespace only */
 if(token_count) *token_count=tokens;
 return have_root?0:1;
}

enum file_kind { KIND_KERNEL,KIND_INITRD,KIND_CMDLINE,KIND_VRAM,KIND_UNKNOWN };
static const char *const kind_names[]={
 BOOTMEDIA_KERNEL_NAME,BOOTMEDIA_INITRD_NAME,
 BOOTMEDIA_CMDLINE_NAME,BOOTMEDIA_VRAM_NAME
};
static enum file_kind classify(const char *base,int *case_differs){
 *case_differs=0;
 for(int k=0;k<4;k++){
  if(strcmp(base,kind_names[k])==0) return (enum file_kind)k;
  if(name_equal_ci(base,kind_names[k])){
   *case_differs=1;
   return (enum file_kind)k;
  }
 }
 return KIND_UNKNOWN;
}

int bootmedia_check(const bootmedia_entry_t *entries,size_t count,
                    const bootmedia_options_t *options,
                    bootmedia_report_t *report){
 if(count>0&&!entries) return -1;
 bootmedia_report_t r;
 memset(&r,0,sizeof r);
 r.vram_bytes=BOOTMEDIA_DEFAULT_VRAM_BYTES;
 r.vram_is_default=1;
 unsigned long long partition=BOOTMEDIA_DEFAULT_PARTITION_BYTES;
 int strict=0;
 if(options){
  if(options->boot_partition_bytes>0)
   partition=options->boot_partition_bytes;
  strict=options->require_text_files!=0;
 }
 int seen[4]={0,0,0,0};
 for(size_t i=0;i<count;i++){
  const bootmedia_entry_t *e=&entries[i];
  if(!e->name||e->name[0]=='\0'){
   r.issues|=BOOTMEDIA_ISSUE_BAD_ENTRY;
   continue;
  }
  const char *base=base_name(e->name);
  if(base[0]=='\0'){ /* path ending in a separator: a directory */
   r.issues|=BOOTMEDIA_ISSUE_BAD_ENTRY;
   continue;
  }
  r.total_bytes+=e->size;
  int case_differs=0;
  enum file_kind kind=classify(base,&case_differs);
  if(kind==KIND_UNKNOWN){
   r.issues|=BOOTMEDIA_ISSUE_UNKNOWN_FILE;
   continue;
  }
  if(case_differs) r.issues|=BOOTMEDIA_ISSUE_NAME_CASE;
  if(seen[kind]){
   r.issues|=BOOTMEDIA_ISSUE_DUPLICATE_FILE;
   continue; /* first occurrence wins */
  }
  seen[kind]=1;
  if(e->size==0) r.issues|=BOOTMEDIA_ISSUE_EMPTY_FILE;
  if(e->size>BOOTMEDIA_FAT32_MAX_FILE_BYTES)
   r.issues|=BOOTMEDIA_ISSUE_FILE_TOO_LARGE;
  switch(kind){
  case KIND_KERNEL:
   r.has_kernel=1; r.kernel_bytes=e->size;
   if(e->size>0&&e->size<BOOTMEDIA_KERNEL_MIN_BYTES)
    r.issues|=BOOTMEDIA_ISSUE_FILE_TOO_SMALL;
   break;
  case KIND_INITRD:
   r.has_initrd=1; r.initrd_bytes=e->size;
   if(e->size>0&&e->size<BOOTMEDIA_INITRD_MIN_BYTES)
    r.issues|=BOOTMEDIA_ISSUE_FILE_TOO_SMALL;
   break;
  case KIND_CMDLINE:
   r.has_cmdline=1; r.cmdline_bytes=e->size;
   if(e->size>BOOTMEDIA_TEXT_MAX_BYTES)
    r.issues|=BOOTMEDIA_ISSUE_FILE_TOO_LARGE;
   if(!e->text){
    r.issues|=BOOTMEDIA_ISSUE_CONTENT_UNCHECKED;
   }else if((unsigned long long)strlen(e->text)>e->size){
    r.issues|=BOOTMEDIA_ISSUE_BAD_ENTRY; /* contents longer than file */
   }else{
    int rc=bootmedia_parse_cmdline(e->text,r.root_label,
                                   sizeof r.root_label,&r.cmdline_tokens);
    if(rc<0) r.issues|=BOOTMEDIA_ISSUE_BAD_CMDLINE;
    else if(rc>0) r.issues|=BOOTMEDIA_ISSUE_CMDLINE_NO_ROOT;
   }
   break;
  case KIND_VRAM:
   r.has_vram=1; r.vram_file_bytes=e->size;
   if(e->size>BOOTMEDIA_TEXT_MAX_BYTES)
    r.issues|=BOOTMEDIA_ISSUE_FILE_TOO_LARGE;
   if(!e->text){
    r.issues|=BOOTMEDIA_ISSUE_CONTENT_UNCHECKED;
   }else if((unsigned long long)strlen(e->text)>e->size){
    r.issues|=BOOTMEDIA_ISSUE_BAD_ENTRY;
   }else{
    unsigned long long value=0;
    if(bootmedia_parse_vram(e->text,&value)!=0){
     r.issues|=BOOTMEDIA_ISSUE_BAD_VRAM;
     r.vram_bytes=0; r.vram_is_default=0;
    }else if(value==0||value>BOOTMEDIA_VRAM_MAX_BYTES||
             value%(1024ULL*1024ULL)!=0){
     r.issues|=BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE;
     r.vram_bytes=value; r.vram_is_default=0;
    }else{
     r.vram_bytes=value; r.vram_is_default=0;
    }
   }
   break;
  case KIND_UNKNOWN:
   break; /* handled above */
  }
 }
 if(!r.has_kernel) r.issues|=BOOTMEDIA_ISSUE_MISSING_KERNEL;
 if(!r.has_initrd) r.issues|=BOOTMEDIA_ISSUE_MISSING_INITRD;
 if(!r.has_cmdline) r.issues|=BOOTMEDIA_ISSUE_MISSING_CMDLINE;
 if(!r.has_vram) r.issues|=BOOTMEDIA_ISSUE_MISSING_VRAM;
 if(r.total_bytes>partition) r.issues|=BOOTMEDIA_ISSUE_TOTAL_TOO_LARGE;
 /* In strict mode the two text files are required, so their
    missing-bits count as errors instead of warnings. */
 unsigned warnings=r.issues&BOOTMEDIA_WARNING_MASK;
 if(strict)
  warnings&=~(unsigned)(BOOTMEDIA_ISSUE_MISSING_CMDLINE|
                        BOOTMEDIA_ISSUE_MISSING_VRAM);
 unsigned errors=r.issues&~warnings;
 for(unsigned bit=1;bit!=0;bit<<=1){
  if(errors&bit) r.error_count++;
  if(warnings&bit) r.warning_count++;
 }
 if(report) *report=r;
 return r.error_count>0?1:0;
}

const char *bootmedia_issue_name(unsigned issue_bit){
 switch(issue_bit){
 case BOOTMEDIA_ISSUE_MISSING_KERNEL: return "missing-kernel";
 case BOOTMEDIA_ISSUE_MISSING_INITRD: return "missing-initrd";
 case BOOTMEDIA_ISSUE_MISSING_CMDLINE: return "missing-cmdline";
 case BOOTMEDIA_ISSUE_MISSING_VRAM: return "missing-vram";
 case BOOTMEDIA_ISSUE_EMPTY_FILE: return "empty-file";
 case BOOTMEDIA_ISSUE_FILE_TOO_SMALL: return "file-too-small";
 case BOOTMEDIA_ISSUE_FILE_TOO_LARGE: return "file-too-large";
 case BOOTMEDIA_ISSUE_TOTAL_TOO_LARGE: return "total-too-large";
 case BOOTMEDIA_ISSUE_DUPLICATE_FILE: return "duplicate-file";
 case BOOTMEDIA_ISSUE_UNKNOWN_FILE: return "unknown-file";
 case BOOTMEDIA_ISSUE_NAME_CASE: return "name-case";
 case BOOTMEDIA_ISSUE_BAD_ENTRY: return "bad-entry";
 case BOOTMEDIA_ISSUE_CONTENT_UNCHECKED: return "content-unchecked";
 case BOOTMEDIA_ISSUE_BAD_CMDLINE: return "bad-cmdline";
 case BOOTMEDIA_ISSUE_CMDLINE_NO_ROOT: return "cmdline-no-root";
 case BOOTMEDIA_ISSUE_BAD_VRAM: return "bad-vram";
 case BOOTMEDIA_ISSUE_VRAM_OUT_OF_RANGE: return "vram-out-of-range";
 default: return "unknown";
 }
}

int bootmedia_format_report(const bootmedia_report_t *report,
                            char *buf,size_t buf_size){
 if(!report||!buf||buf_size==0) return -1;
 int n=snprintf(buf,buf_size,
  "bootmedia: %s (kernel %llu bytes, initrd %llu bytes, "
  "vram %llu MB%s, root=%s%s, %d errors, %d warnings)",
  report->error_count>0?"NOT BOOTABLE":"ok",
  report->kernel_bytes,report->initrd_bytes,
  report->vram_bytes/(1024ULL*1024ULL),
  report->vram_is_default?" default":"",
  report->root_label[0]?"LABEL=":"(none)",
  report->root_label,
  report->error_count,report->warning_count);
 if(n<0||(size_t)n>=buf_size) return -1;
 return n;
}
