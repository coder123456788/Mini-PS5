#include "diag.h"
#include <stdio.h>
#include <string.h>
void diag_init(diag_t *d,diag_entry_t *s,size_t cap){
 if(!d) return;
 d->entries=s; d->capacity=s?cap:0;
 d->head=d->count=0; d->next_seq=1; d->dropped=0;
}
int diag_push(diag_t *d,int level,int32_t code,int64_t value,const char *msg){
 if(!d||!d->entries||!d->capacity||level<DIAG_DEBUG||level>DIAG_ERROR) return -1;
 diag_entry_t *e=&d->entries[d->head];
 e->seq=d->next_seq++; e->level=(uint8_t)level; e->code=code; e->value=value;
 if(msg){ strncpy(e->msg,msg,DIAG_MSG_MAX-1); e->msg[DIAG_MSG_MAX-1]='\0'; }
 else e->msg[0]='\0';
 d->head=(d->head+1)%d->capacity;
 if(d->count<d->capacity) d->count++; else d->dropped++;
 return 0;
}
const diag_entry_t *diag_get(const diag_t *d,size_t i){
 if(!d||i>=d->count) return NULL;
 size_t start=(d->head+d->capacity-d->count)%d->capacity;
 return &d->entries[(start+i)%d->capacity];
}
const char *diag_level_name(int l){
 switch(l){case 0:return "debug";case 1:return "info";
 case 2:return "warn";case 3:return "error";default:return "unknown";}
}
int diag_format(const diag_t *d,char *buf,size_t n){
 if(!d||!buf||!n) return -1;
 int w=snprintf(buf,n,"diag count=%zu dropped=%llu\n",d->count,
  (unsigned long long)d->dropped);
 if(w<0||(size_t)w>=n) return -1;
 size_t off=(size_t)w;
 for(size_t i=0;i<d->count;i++){
  const diag_entry_t *e=diag_get(d,i);
  w=snprintf(buf+off,n-off,"#%u %s code=%d value=%lld %s\n",e->seq,
   diag_level_name(e->level),e->code,(long long)e->value,e->msg);
  if(w<0||(size_t)w>=n-off) return -1;
  off+=(size_t)w;
 }
 return (int)off;
}
