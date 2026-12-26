/* hwcompat_check: compare a key:value hardware report against
 * the documented PS5 Slim specification (src/hwcompat.*).
 *
 * The report is host-measured (measured on the PC / PS4-Linux
 * host that produced it) or unverified text from a file; the spec
 * it is compared against is documented-not-measured. Matching the
 * documented spec is NOT PS5 detection, and a mismatch only means
 * the report differs from the documented spec -- it does not mean
 * the host is faulty. Nothing here connects to or modifies a
 * console, and a firmware mismatch is never a reason to update:
 * firmware 14.40 is the preserved target.
 *
 * Usage: hwcompat_check [--strict] [report-file | -]
 *   With no file, this host is measured with hwinfo_host_query()
 *   and its host-measured report is compared. "-" reads stdin.
 *   --strict  unknown (absent/unmeasured) fields also fail.
 * Exit codes: 0 = no mismatches (unknowns allowed unless
 *             --strict), 1 = mismatches found,
 *             2 = usage error, unreadable file, or no recognised
 *             hardware fields in the report. */
#include "../src/hwcompat.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define REPORT_CAP (256u*1024u)

/* Read a whole stream, capped; NULL on error. Caller frees. */
static char *read_stream(FILE *fp){
 char *buf=(char*)malloc(REPORT_CAP+1);
 if(!buf) return NULL;
 size_t n=fread(buf,1,REPORT_CAP,fp);
 if(ferror(fp)&&n==0){ free(buf); return NULL; }
 buf[n]='\0';
 return buf;
}
static void usage(FILE *out){
 fprintf(out,
  "usage: hwcompat_check [--strict] [report-file | -]\n"
  "Compare a key:value hardware report (host-measured or from a\n"
  "file) against the documented PS5 Slim spec "
  "(documented-not-measured).\n"
  "With no file, this host is measured and compared. "
  "Matching is not\nPS5 detection.\n"
  "  --strict  unknown fields also fail\n"
  "exit codes: 0 no mismatches, 1 mismatches, 2 usage/IO/parse "
  "error\n");
}

int main(int argc,char **argv){
 int strict=0;
 const char *path=NULL;
 for(int i=1;i<argc;i++){
  if(strcmp(argv[i],"--strict")==0) strict=1;
  else if(strcmp(argv[i],"--help")==0||strcmp(argv[i],"-h")==0){
   usage(stdout);
   return 0;
  }else if(argv[i][0]=='-'&&argv[i][1]!='\0'&&strcmp(argv[i],"-")!=0){
   fprintf(stderr,"hwcompat_check: unknown option \"%s\"\n",argv[i]);
   usage(stderr);
   return 2;
  }else if(!path) path=argv[i];
  else{
   fprintf(stderr,"hwcompat_check: exactly one report file expected\n");
   usage(stderr);
   return 2;
  }
 }

 char *text=NULL;
 if(!path){
  /* Measure this host and compare its own report. Labelled
     host-measured by hwinfo_host_format_report, never a PS5. */
  host_hwinfo_t host;
  if(hwinfo_host_query(&host)!=0){
   fprintf(stderr,"hwcompat_check: could not measure this host\n");
   return 2;
  }
  text=(char*)malloc(4096);
  if(!text||hwinfo_host_format_report(&host,text,4096)<0){
   fprintf(stderr,"hwcompat_check: could not format host report\n");
   free(text);
   return 2;
  }
  printf("report: this host, measured just now (host-measured, "
         "not a PS5)\n");
 }else if(strcmp(path,"-")==0){
  text=read_stream(stdin);
  if(!text){
   fprintf(stderr,"hwcompat_check: could not read stdin\n");
   return 2;
  }
  printf("report: stdin (unverified text)\n");
 }else{
  FILE *fp=fopen(path,"r");
  if(!fp){
   fprintf(stderr,"hwcompat_check: cannot read report file \"%s\"\n",
           path);
   return 2;
  }
  text=read_stream(fp);
  fclose(fp);
  if(!text){
   fprintf(stderr,"hwcompat_check: could not read report file \"%s\"\n",
           path);
   return 2;
  }
  printf("report: %s (unverified text unless its source line says "
         "host-measured)\n",path);
 }

 hwcompat_report_t report;
 if(hwcompat_parse_report(text,&report)!=0){
  fprintf(stderr,"hwcompat_check: no recognised hardware fields "
                 "in report (want key: value lines such as "
                 "host_cpu_logical: 16)\n");
  free(text);
  return 2;
 }
 free(text);
 hwcompat_result_t result;
 int rc=hwcompat_compare(&report,strict,&result);
 static char out[8192];
 if(hwcompat_format_result(&report,&result,out,sizeof out)<0){
  fprintf(stderr,"hwcompat_check: report too large to format\n");
  return 2;
 }
 fputs(out,stdout);
 printf("result: %s (%d match, %d MISMATCH, %d unknown%s)\n",
        rc==0?"PASS (no mismatches)":"FAIL (differs from documented spec)",
        result.match_count,result.mismatch_count,result.unknown_count,
        strict&&result.mismatch_count==0&&result.unknown_count>0?
         "; unknowns fail under --strict":"");
 return rc==0?0:1;
}
