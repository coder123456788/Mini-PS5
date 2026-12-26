#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
/* bootmedia_check: scan a directory holding a copy of the Linux
 * USB boot partition and validate it with src/bootmedia.*.
 *
 * This is the platform-facing half the pure bootmedia module
 * deliberately lacks: it enumerates the directory (POSIX dirent /
 * Windows FindFirstFile), stats each file, reads the two small
 * text files, and feeds the listing to bootmedia_check(). It only
 * reads the directory it is pointed at; it writes nothing and
 * touches no console. Layout sanity only: a pass says nothing
 * about whether a firmware can boot Linux (support ends at 13.60;
 * 14.40 is blocked, see docs/BOOT-CHAIN.md).
 *
 * Usage: bootmedia_check [--strict] <directory>
 *   --strict  cmdline.txt/vram.txt are required (loader defaults
 *             do not count) and any warning also fails the check.
 * Exit codes: 0 = pass (warnings allowed unless --strict),
 *             1 = validation failed,
 *             2 = usage error or directory cannot be read. */
#include "../src/bootmedia.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#else
#include <dirent.h>
#include <sys/stat.h>
#endif

#define MAX_ENTRIES 1024

typedef struct {
 char *name;                 /* owned */
 unsigned long long size;
 char *text;                 /* owned, text files only, else NULL */
} scanned_t;

static char *dup_text(const char *s){
 size_t n=strlen(s)+1;
 char *copy=(char*)malloc(n);
 if(copy) memcpy(copy,s,n);
 return copy;
}
static int ends_with_separator(const char *path){
 size_t n=strlen(path);
 return n>0&&(path[n-1]=='/'||path[n-1]=='\\');
}
/* Join dir + name into a fresh allocation; NULL on OOM. */
static char *join_path(const char *dir,const char *name){
 size_t dl=strlen(dir),nl=strlen(name);
 int sep=ends_with_separator(dir)?0:1;
 char *path=(char*)malloc(dl+(size_t)sep+nl+1);
 if(!path) return NULL;
 memcpy(path,dir,dl);
 if(sep) path[dl++]='/';
 memcpy(path+dl,name,nl+1);
 return path;
}
static int name_equal_ci(const char *a,const char *b){
 while(*a&&*b){
  char ca=*a>='A'&&*a<='Z'?(char)(*a-'A'+'a'):*a;
  char cb=*b>='A'&&*b<='Z'?(char)(*b-'A'+'a'):*b;
  if(ca!=cb) return 0;
  a++; b++;
 }
 return *a=='\0'&&*b=='\0';
}
static int is_text_name(const char *name){
 return name_equal_ci(name,BOOTMEDIA_CMDLINE_NAME)||
        name_equal_ci(name,BOOTMEDIA_VRAM_NAME);
}
/* Read up to cap bytes of a small text file, NUL-terminated.
 * NULL when unreadable (the checker then flags it unchecked). */
static char *read_text_capped(const char *path,unsigned long long size){
 unsigned long long cap=BOOTMEDIA_TEXT_MAX_BYTES+1;
 unsigned long long want=size<cap?size:cap;
 FILE *fp=fopen(path,"rb");
 if(!fp) return NULL;
 char *buf=(char*)malloc((size_t)want+1);
 if(!buf){ fclose(fp); return NULL; }
 size_t got=fread(buf,1,(size_t)want,fp);
 fclose(fp);
 buf[got]='\0';
 return buf;
}

static int add_entry(scanned_t *entries,size_t *count,const char *dir,
                     const char *name,unsigned long long size){
 if(*count>=MAX_ENTRIES) return -2;
 scanned_t *e=&entries[*count];
 e->name=dup_text(name);
 e->size=size;
 e->text=NULL;
 if(!e->name) return -1;
 if(is_text_name(name)){
  char *path=join_path(dir,name);
  if(path){ e->text=read_text_capped(path,size); free(path); }
 }
 (*count)++;
 return 0;
}

/* Enumerate regular files in dir. Returns 0 ok, -1 cannot open,
 * -2 too many entries / out of memory. Subdirectories are skipped:
 * the boot partition layout is flat. */
static int scan_directory(const char *dir,scanned_t *entries,size_t *count){
 *count=0;
#if defined(_WIN32)
 char *pattern=join_path(dir,"*");
 if(!pattern) return -2;
 WIN32_FIND_DATAA find;
 HANDLE handle=FindFirstFileA(pattern,&find);
 free(pattern);
 if(handle==INVALID_HANDLE_VALUE) return -1;
 int rc=0;
 do{
  if(find.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY) continue;
  unsigned long long size=
   ((unsigned long long)find.nFileSizeHigh<<32)|find.nFileSizeLow;
  rc=add_entry(entries,count,dir,find.cFileName,size);
  if(rc!=0) break;
 }while(FindNextFileA(handle,&find));
 FindClose(handle);
 return rc;
#else
 DIR *handle=opendir(dir);
 if(!handle) return -1;
 int rc=0;
 struct dirent *item;
 while((item=readdir(handle))!=NULL){
  if(strcmp(item->d_name,".")==0||strcmp(item->d_name,"..")==0) continue;
  char *path=join_path(dir,item->d_name);
  if(!path){ rc=-2; break; }
  struct stat st;
  int stat_rc=stat(path,&st);
  free(path);
  if(stat_rc!=0) continue; /* vanished/unreadable: not a boot file */
  if(!S_ISREG(st.st_mode)) continue;
  rc=add_entry(entries,count,dir,item->d_name,
               (unsigned long long)st.st_size);
  if(rc!=0) break;
 }
 closedir(handle);
 return rc;
#endif
}
static void free_entries(scanned_t *entries,size_t count){
 for(size_t i=0;i<count;i++){ free(entries[i].name); free(entries[i].text); }
}
/* Exact-name match first, then case-insensitive (FAT32). */
static const scanned_t *find_file(const scanned_t *entries,size_t count,
                                  const char *name){
 const scanned_t *ci=NULL;
 for(size_t i=0;i<count;i++){
  if(strcmp(entries[i].name,name)==0) return &entries[i];
  if(!ci&&name_equal_ci(entries[i].name,name)) ci=&entries[i];
 }
 return ci;
}
static int is_known_name(const char *name){
 return name_equal_ci(name,BOOTMEDIA_KERNEL_NAME)||
        name_equal_ci(name,BOOTMEDIA_INITRD_NAME)||
        name_equal_ci(name,BOOTMEDIA_CMDLINE_NAME)||
        name_equal_ci(name,BOOTMEDIA_VRAM_NAME);
}

/* Per-file verdict lines. The overall verdict comes from
 * bootmedia_check(); these lines explain it per file using the
 * same constants and parsers. */
static void report_binary(const scanned_t *entries,size_t count,
                          const char *name,unsigned long long min_bytes,
                          const char *what){
 const scanned_t *e=find_file(entries,count,name);
 if(!e){ printf("%s: FAIL missing (%s is required)\n",name,what); return; }
 if(strcmp(e->name,name)!=0)
  printf("%s: WARN name case differs from documented \"%s\" "
         "(FAT32 finds it, the loader may not)\n",e->name,name);
 if(e->size==0)
  printf("%s: FAIL empty file (0 bytes)\n",name);
 else if(e->size<min_bytes)
  printf("%s: FAIL too small (%llu bytes, minimum sane %llu; "
         "truncated or wrong file?)\n",name,e->size,min_bytes);
 else if(e->size>BOOTMEDIA_FAT32_MAX_FILE_BYTES)
  printf("%s: FAIL too large for FAT32 (%llu bytes)\n",name,e->size);
 else
  printf("%s: PASS (%llu bytes)\n",name,e->size);
}
static void report_cmdline(const scanned_t *entries,size_t count,int strict){
 const char *name=BOOTMEDIA_CMDLINE_NAME;
 const scanned_t *e=find_file(entries,count,name);
 if(!e){
  printf("%s: %s missing (%s)\n",name,strict?"FAIL":"WARN",
   strict?"required with --strict":
          "loader default command line would be used");
  return;
 }
 if(strcmp(e->name,name)!=0)
  printf("%s: WARN name case differs from documented \"%s\"\n",
         e->name,name);
 if(e->size==0){ printf("%s: FAIL empty file (0 bytes)\n",name); return; }
 if(e->size>BOOTMEDIA_TEXT_MAX_BYTES){
  printf("%s: FAIL too large for a text file (%llu bytes)\n",
         name,e->size);
  return;
 }
 if(!e->text){
  printf("%s: WARN present (%llu bytes) but contents unreadable, "
         "unchecked\n",name,e->size);
  return;
 }
 char label[BOOTMEDIA_ROOT_LABEL_MAX];
 int tokens=0;
 int rc=bootmedia_parse_cmdline(e->text,label,sizeof label,&tokens);
 if(rc<0)
  printf("%s: FAIL bad cmdline (empty, over-long or control "
         "characters)\n",name);
 else if(rc>0)
  printf("%s: FAIL no root= token (%d tokens; root filesystem "
         "would not be found)\n",name,tokens);
 else
  printf("%s: PASS (%d tokens, root=%s%s)\n",name,tokens,
         label[0]?"LABEL=":"(non-label)",label);
}
static void report_vram(const scanned_t *entries,size_t count,int strict){
 const char *name=BOOTMEDIA_VRAM_NAME;
 const scanned_t *e=find_file(entries,count,name);
 if(!e){
  printf("%s: %s missing (%s)\n",name,strict?"FAIL":"WARN",
   strict?"required with --strict":
          "loader default 0x20000000 = 512 MB would be used");
  return;
 }
 if(strcmp(e->name,name)!=0)
  printf("%s: WARN name case differs from documented \"%s\"\n",
         e->name,name);
 if(e->size==0){ printf("%s: FAIL empty file (0 bytes)\n",name); return; }
 if(e->size>BOOTMEDIA_TEXT_MAX_BYTES){
  printf("%s: FAIL too large for a text file (%llu bytes)\n",
         name,e->size);
  return;
 }
 if(!e->text){
  printf("%s: WARN present (%llu bytes) but contents unreadable, "
         "unchecked\n",name,e->size);
  return;
 }
 unsigned long long value=0;
 if(bootmedia_parse_vram(e->text,&value)!=0)
  printf("%s: FAIL bad vram value (want one decimal or 0x hex "
         "number, e.g. 0x20000000)\n",name);
 else if(value==0||value>BOOTMEDIA_VRAM_MAX_BYTES||
         value%(1024ULL*1024ULL)!=0)
  printf("%s: FAIL vram out of range (%llu bytes; want a "
         "MiB-aligned size up to %llu)\n",
         name,value,BOOTMEDIA_VRAM_MAX_BYTES);
 else
  printf("%s: PASS (%llu bytes = %llu MB)\n",
         name,value,value/(1024ULL*1024ULL));
}

static void usage(FILE *out){
 fprintf(out,
  "usage: bootmedia_check [--strict] <directory>\n"
  "Scan a copy of the Linux USB boot partition (bzImage, "
  "initrd.img,\n"
  "cmdline.txt, vram.txt) and validate its layout.\n"
  "  --strict  require cmdline.txt/vram.txt; warnings also fail\n"
  "exit codes: 0 pass, 1 validation failed, 2 usage/IO error\n");
}

int main(int argc,char **argv){
 int strict=0;
 const char *dir=NULL;
 for(int i=1;i<argc;i++){
  if(strcmp(argv[i],"--strict")==0) strict=1;
  else if(strcmp(argv[i],"--help")==0||strcmp(argv[i],"-h")==0){
   usage(stdout);
   return 0;
  }else if(argv[i][0]=='-'&&argv[i][1]!='\0'){
   fprintf(stderr,"bootmedia_check: unknown option \"%s\"\n",argv[i]);
   usage(stderr);
   return 2;
  }else if(!dir) dir=argv[i];
  else{
   fprintf(stderr,"bootmedia_check: exactly one directory expected\n");
   usage(stderr);
   return 2;
  }
 }
 if(!dir){ usage(stderr); return 2; }

 static scanned_t entries[MAX_ENTRIES];
 size_t count=0;
 int scan_rc=scan_directory(dir,entries,&count);
 if(scan_rc==-1){
  fprintf(stderr,"bootmedia_check: cannot read directory \"%s\"\n",dir);
  return 2;
 }
 if(scan_rc!=0){
  fprintf(stderr,"bootmedia_check: too many files or out of memory "
                 "scanning \"%s\"\n",dir);
  free_entries(entries,count);
  return 2;
 }

 static bootmedia_entry_t listing[MAX_ENTRIES];
 for(size_t i=0;i<count;i++){
  listing[i].name=entries[i].name;
  listing[i].size=entries[i].size;
  listing[i].text=entries[i].text;
 }
 bootmedia_options_t options;
 options.boot_partition_bytes=0; /* documented 500 MiB */
 options.require_text_files=strict;
 bootmedia_report_t report;
 int check_rc=bootmedia_check(listing,count,&options,&report);

 printf("bootmedia_check: %s%s\n",dir,strict?" (--strict)":"");
 report_binary(entries,count,BOOTMEDIA_KERNEL_NAME,
               BOOTMEDIA_KERNEL_MIN_BYTES,"kernel image");
 report_binary(entries,count,BOOTMEDIA_INITRD_NAME,
               BOOTMEDIA_INITRD_MIN_BYTES,"initial ramdisk");
 report_cmdline(entries,count,strict);
 report_vram(entries,count,strict);
 for(size_t i=0;i<count;i++)
  if(!is_known_name(entries[i].name))
   printf("%s: WARN unknown extra file (%llu bytes; ignored by "
          "the loader, counted against the partition size)\n",
          entries[i].name,entries[i].size);
 if(report.issues!=0){
  printf("issues:");
  for(unsigned bit=1;bit!=0;bit<<=1)
   if(report.issues&bit) printf(" %s",bootmedia_issue_name(bit));
  printf("\n");
 }
 char summary[512];
 if(bootmedia_format_report(&report,summary,sizeof summary)>0)
  printf("%s\n",summary);
 int failed=check_rc!=0||(strict&&report.warning_count>0);
 printf("result: %s (%d errors, %d warnings%s)\n",
        failed?"FAIL":"PASS",report.error_count,report.warning_count,
        strict&&report.warning_count>0&&check_rc==0?
         "; warnings fail under --strict":"");
 free_entries(entries,count);
 return failed?1:0;
}
