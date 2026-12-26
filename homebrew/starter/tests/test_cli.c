#if !defined(_WIN32) && !defined(_POSIX_C_SOURCE)
#define _POSIX_C_SOURCE 200809L
#endif
/* CLI tools end-to-end: builds temp fixtures on disk (a fake boot
 * partition directory and hardware report files), runs the built
 * bootmedia_check / hwcompat_check binaries via system(), and
 * checks exit codes and output. Run from homebrew/starter by
 * `make test`, which builds the tools first. Fixtures are removed
 * again at the end; nothing outside the working directory is
 * touched. */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#if defined(_WIN32)
#include <direct.h>
#else
#include <sys/stat.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>
#endif

#define FIXTURE_DIR "test_cli_bootmedia"
#define OUT_FILE "test_cli_output.txt"

static void make_dir(const char *path){
#if defined(_WIN32)
 _mkdir(path);
#else
 mkdir(path,0777);
#endif
}
static void remove_dir(const char *path){
#if defined(_WIN32)
 _rmdir(path);
#else
 rmdir(path);
#endif
}
static void write_bytes(const char *path,size_t bytes){
 FILE *fp=fopen(path,"wb");
 assert(fp!=NULL);
 static const char zeros[4096]={0};
 while(bytes>0){
  size_t chunk=bytes<sizeof zeros?bytes:sizeof zeros;
  assert(fwrite(zeros,1,chunk,fp)==chunk);
  bytes-=chunk;
 }
 assert(fclose(fp)==0);
}
static void write_text(const char *path,const char *text){
 FILE *fp=fopen(path,"w");
 assert(fp!=NULL);
 assert(fputs(text,fp)>=0);
 assert(fclose(fp)==0);
}
static void fixture_path(char *dst,size_t cap,const char *name){
 snprintf(dst,cap,"%s/%s",FIXTURE_DIR,name);
}
static void remove_fixture(const char *name){
 char path[256];
 fixture_path(path,sizeof path,name);
 remove(path);
}
/* Tool path with or without .exe, whichever was built. */
static const char *tool_path(const char *name,char *dst,size_t cap){
 snprintf(dst,cap,"./%s",name);
 FILE *fp=fopen(dst,"rb");
 if(fp){ fclose(fp); return dst; }
 snprintf(dst,cap,"./%s.exe",name);
 fp=fopen(dst,"rb");
 assert(fp!=NULL); /* make test must build the tools first */
 fclose(fp);
 return dst;
}
/* Run a command, capturing combined output; return its exit code. */
static int run_capture(const char *command,char *out,size_t cap){
 char full[1024];
 snprintf(full,sizeof full,"%s > %s 2>&1",command,OUT_FILE);
 int rc=system(full);
 FILE *fp=fopen(OUT_FILE,"r");
 assert(fp!=NULL);
 size_t n=fread(out,1,cap-1,fp);
 out[n]='\0';
 fclose(fp);
#if defined(_WIN32)
 return rc;
#else
 assert(WIFEXITED(rc));
 return WEXITSTATUS(rc);
#endif
}

int main(void){
 char cmd[1024],out[8192],path[256],tool[128];

 /* ---- bootmedia_check fixtures: documented four-file layout ---- */
 remove_fixture("bzImage"); remove_fixture("initrd.img");
 remove_fixture("cmdline.txt"); remove_fixture("vram.txt");
 remove_fixture("extra.sh");
 remove_dir(FIXTURE_DIR);
 make_dir(FIXTURE_DIR);
 fixture_path(path,sizeof path,"bzImage");
 write_bytes(path,128*1024);
 fixture_path(path,sizeof path,"initrd.img");
 write_bytes(path,64*1024);
 fixture_path(path,sizeof path,"cmdline.txt");
 write_text(path,"root=LABEL=ubuntu2604 rootwait console=tty0\n");
 fixture_path(path,sizeof path,"vram.txt");
 write_text(path,"0x20000000\n");

 snprintf(cmd,sizeof cmd,"%s %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==0);
 assert(strstr(out,"bzImage: PASS"));
 assert(strstr(out,"initrd.img: PASS"));
 assert(strstr(out,"cmdline.txt: PASS"));
 assert(strstr(out,"root=LABEL=ubuntu2604"));
 assert(strstr(out,"vram.txt: PASS"));
 assert(strstr(out,"result: PASS"));
 /* strict passes too when all four files are present and sane */
 snprintf(cmd,sizeof cmd,"%s --strict %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==0);

 /* missing vram.txt: warning + loader default, pass normally,
    fail under --strict */
 remove_fixture("vram.txt");
 snprintf(cmd,sizeof cmd,"%s %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==0);
 assert(strstr(out,"vram.txt: WARN missing"));
 assert(strstr(out,"missing-vram"));
 snprintf(cmd,sizeof cmd,"%s --strict %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==1);
 assert(strstr(out,"vram.txt: FAIL missing"));
 assert(strstr(out,"result: FAIL"));

 /* bad vram content fails with a reason */
 fixture_path(path,sizeof path,"vram.txt");
 write_text(path,"lots\n");
 snprintf(cmd,sizeof cmd,"%s %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==1);
 assert(strstr(out,"vram.txt: FAIL bad vram"));
 assert(strstr(out,"bad-vram"));

 /* truncated kernel and missing initrd fail per-file */
 fixture_path(path,sizeof path,"vram.txt");
 write_text(path,"0x20000000\n");
 fixture_path(path,sizeof path,"bzImage");
 write_bytes(path,100);
 remove_fixture("initrd.img");
 snprintf(cmd,sizeof cmd,"%s %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==1);
 assert(strstr(out,"bzImage: FAIL too small"));
 assert(strstr(out,"initrd.img: FAIL missing"));

 /* unknown extra file warns but does not fail (non-strict) */
 fixture_path(path,sizeof path,"bzImage");
 write_bytes(path,128*1024);
 fixture_path(path,sizeof path,"initrd.img");
 write_bytes(path,64*1024);
 fixture_path(path,sizeof path,"extra.sh");
 write_text(path,"#!/bin/sh\n");
 snprintf(cmd,sizeof cmd,"%s %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==0);
 assert(strstr(out,"extra.sh: WARN unknown extra file"));
 snprintf(cmd,sizeof cmd,"%s --strict %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==1); /* warning fails strict */

 /* usage / IO errors exit 2 */
 snprintf(cmd,sizeof cmd,"%s",
          tool_path("bootmedia_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==2);
 assert(strstr(out,"usage: bootmedia_check"));
 snprintf(cmd,sizeof cmd,"%s no_such_dir_xyz",
          tool_path("bootmedia_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==2);
 snprintf(cmd,sizeof cmd,"%s --bogus %s",
          tool_path("bootmedia_check",tool,sizeof tool),FIXTURE_DIR);
 assert(run_capture(cmd,out,sizeof out)==2);
 snprintf(cmd,sizeof cmd,"%s --help",
          tool_path("bootmedia_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==0);

 remove_fixture("bzImage"); remove_fixture("initrd.img");
 remove_fixture("cmdline.txt"); remove_fixture("vram.txt");
 remove_fixture("extra.sh");
 remove_dir(FIXTURE_DIR);

 /* ---- hwcompat_check fixtures ---- */
 write_text("test_cli_host.txt",
  "host_arch: x86_64\n"
  "host_cpu: AMD Ryzen 5 5600\n"
  "host_cpu_logical: 12\n"
  "host_ram_total_mb: 32768\n"
  "source: host-measured (measured on this host, not a PS5)\n");
 snprintf(cmd,sizeof cmd,"%s test_cli_host.txt",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==1); /* mismatches flagged */
 assert(strstr(out,"MISMATCH"));
 assert(strstr(out,"host-measured"));
 assert(strstr(out,"documented-not-measured"));
 assert(strstr(out,"not PS5 detection"));
 assert(strstr(out,"result: FAIL"));

 write_text("test_cli_documented.txt",
  "arch: x86_64\n"
  "cpu: AMD Oberon, 8c/16t Zen 2 up to 3.5 GHz\n"
  "cpu_cores: 8\n"
  "cpu_threads: 16\n"
  "gpu: RDNA 2, 36 CU up to 2.23 GHz\n"
  "ram_mb: 16384\n"
  "storage_gb: 1000\n"
  "firmware: 14.40\n"
  "source: documented-not-measured\n");
 snprintf(cmd,sizeof cmd,"%s --strict test_cli_documented.txt",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==0);
 assert(strstr(out,"result: PASS"));

 /* stdin form, missing file, unparseable report, usage */
 snprintf(cmd,sizeof cmd,"%s - < test_cli_documented.txt",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==0);
 snprintf(cmd,sizeof cmd,"%s no_such_report_xyz.txt",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==2);
 write_text("test_cli_garbage.txt","hello\nworld\n");
 snprintf(cmd,sizeof cmd,"%s test_cli_garbage.txt",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==2);
 assert(strstr(out,"no recognised hardware fields"));
 snprintf(cmd,sizeof cmd,"%s --help",
          tool_path("hwcompat_check",tool,sizeof tool));
 assert(run_capture(cmd,out,sizeof out)==0);
 assert(strstr(out,"usage: hwcompat_check"));

 remove("test_cli_host.txt");
 remove("test_cli_documented.txt");
 remove("test_cli_garbage.txt");
 remove(OUT_FILE);

 puts("test_cli: all tests passed");
 return 0;
}
