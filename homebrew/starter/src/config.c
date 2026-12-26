#include "config.h"
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void config_init(config_t *cfg){ if(cfg) cfg->count=0; }
static const char *skip_ws(const char *p){ while(*p&&isspace((unsigned char)*p)) p++; return p; }
static int copy_trim(char *dst,size_t cap,const char *begin,const char *end){
 while(begin<end&&isspace((unsigned char)*begin)) begin++;
 while(end>begin&&isspace((unsigned char)end[-1])) end--;
 size_t n=(size_t)(end-begin); if(n==0||n>=cap) return -1; memcpy(dst,begin,n); dst[n]='\0'; return 0;
}
int config_parse(config_t *cfg,const char *text){
 if(!cfg||!text) return -1;
 int parsed=0; const char *p=text;
 while(*p){
  const char *line=p; while(*p&&*p!='\n') p++; const char *end=p; if(*p=='\n') p++;
  const char *s=skip_ws(line); if(s>=end||*s=='#') continue;
  const char *eq=NULL; for(const char *q=s;q<end;q++) if(*q=='='){eq=q;break;}
  if(!eq) return -1;
  char key[CONFIG_KEY_MAX], value[CONFIG_VALUE_MAX];
  if(copy_trim(key,sizeof key,s,eq)!=0) return -1;
  /* allow empty value */
  const char *vb=eq+1; while(vb<end&&isspace((unsigned char)*vb)) vb++;
  const char *ve=end; while(ve>vb&&isspace((unsigned char)ve[-1])) ve--;
  size_t vn=(size_t)(ve-vb); if(vn>=sizeof value) return -1; memcpy(value,vb,vn); value[vn]='\0';
  size_t i; for(i=0;i<cfg->count;i++) if(strcmp(cfg->entries[i].key,key)==0) break;
  if(i==cfg->count){ if(cfg->count>=CONFIG_MAX_ENTRIES) return -1; cfg->count++; strcpy(cfg->entries[i].key,key); }
  strcpy(cfg->entries[i].value,value); parsed++;
 }
 return parsed;
}
const char *config_get(const config_t *cfg,const char *key,const char *fallback){
 if(!cfg||!key) return fallback;
 for(size_t i=0;i<cfg->count;i++) if(strcmp(cfg->entries[i].key,key)==0) return cfg->entries[i].value;
 return fallback;
}
int config_get_int(const config_t *cfg,const char *key,int fallback){
 const char *v=config_get(cfg,key,NULL); if(!v||!*v) return fallback;
 char *end=NULL; long n=strtol(v,&end,10); if(!end||*end) return fallback; return (int)n;
}
int config_get_bool(const config_t *cfg,const char *key,int fallback){
 const char *v=config_get(cfg,key,NULL); if(!v) return fallback;
 if(strcmp(v,"1")==0||strcmp(v,"true")==0||strcmp(v,"yes")==0||strcmp(v,"on")==0) return 1;
 if(strcmp(v,"0")==0||strcmp(v,"false")==0||strcmp(v,"no")==0||strcmp(v,"off")==0) return 0;
 return fallback;
}
int config_load_file(config_t *cfg,const char *path){
 if(!cfg||!path||!*path) return -1;
 FILE *fp=fopen(path,"r");
 if(!fp) return -1; /* missing/unreadable: cfg untouched, caller falls back */
 size_t cap=8192,len=0;
 char *buf=(char*)malloc(cap);
 if(!buf){ fclose(fp); return -2; }
 for(;;){
  if(len+1>=cap){
   if(cap>=(size_t)CONFIG_FILE_MAX_BYTES){ free(buf); fclose(fp); return -2; }
   size_t next=cap*2;
   if(next>(size_t)CONFIG_FILE_MAX_BYTES+1) next=(size_t)CONFIG_FILE_MAX_BYTES+1;
   char *grown=(char*)realloc(buf,next);
   if(!grown){ free(buf); fclose(fp); return -2; }
   buf=grown; cap=next;
  }
  size_t want=cap-len-1;
  size_t got=fread(buf+len,1,want,fp);
  len+=got;
  if(got<want){
   if(ferror(fp)){ free(buf); fclose(fp); return -2; }
   break; /* EOF */
  }
 }
 fclose(fp);
 buf[len]='\0';
 int parsed=config_parse(cfg,buf);
 free(buf);
 return parsed<0?-2:parsed;
}
int config_load_file_or_defaults(config_t *cfg,const char *path,const char *defaults_text){
 int parsed=config_load_file(cfg,path);
 if(parsed==-1&&defaults_text){
  int fallback=config_parse(cfg,defaults_text);
  return fallback<0?-2:fallback;
 }
 return parsed;
}
