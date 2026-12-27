#include "../src/elfcheck.h"
#include <stdio.h>
#include <stdlib.h>
int main(int argc,char**argv){
 if(argc!=2){fprintf(stderr,"usage: elf_check <file.elf>\n");return 2;}
 FILE*f=fopen(argv[1],"rb"); if(!f){perror(argv[1]);return 2;}
 fseek(f,0,SEEK_END); long n=ftell(f); fseek(f,0,SEEK_SET);
 if(n<0){fclose(f);return 2;}
 uint8_t*b=malloc(n?n:1);
 if(fread(b,1,(size_t)n,f)!=(size_t)n){free(b);fclose(f);return 2;}
 fclose(f);
 elfcheck_report_t r; int rc=elfcheck_validate(b,(size_t)n,&r);
 char buf[256]; elfcheck_format_report(&r,buf,sizeof buf); puts(buf);
 for(unsigned i=0;i<32;i++)if(r.issues&(1u<<i))
  printf("  %s: %s\n",((1u<<i)&ELFCHECK_WARNING_MASK)?"warn":"error",
         elfcheck_issue_name(1u<<i));
 free(b); return rc?1:0;}
