#include "arena.h"
#include <stdint.h>
#include <string.h>
void arena_init(arena_t *a, void *buffer, size_t capacity){
 if(!a) return;
 a->base=(unsigned char*)buffer;
 a->capacity=buffer?capacity:0; a->used=a->peak=a->alloc_count=a->failed_count=0;
}
static int is_pow2(size_t v){ return v && (v&(v-1))==0; }
void *arena_alloc(arena_t *a, size_t size, size_t alignment){
 if(!a||!a->base||!size||!is_pow2(alignment)||alignment>4096){
  if(a) a->failed_count++;
  return NULL; }
 uintptr_t cur=(uintptr_t)a->base+a->used;
 uintptr_t aligned=(cur+(alignment-1))&~(uintptr_t)(alignment-1);
 size_t pad=(size_t)(aligned-cur);
 if(pad>a->capacity-a->used || size>a->capacity-a->used-pad){
  a->failed_count++; return NULL; }
 void *p=a->base+a->used+pad; a->used+=pad+size; a->alloc_count++;
 if(a->used>a->peak) a->peak=a->used;
 return p;
}
void *arena_alloc_zero(arena_t *a,size_t count,size_t elem,size_t align){
 if(elem && count>SIZE_MAX/elem){ if(a)a->failed_count++; return NULL; }
 void *p=arena_alloc(a,count*elem,align);
 if(p) memset(p,0,count*elem);
 return p;
}
char *arena_strdup(arena_t *a,const char *s){
 if(!s){ if(a)a->failed_count++; return NULL; }
 size_t n=strlen(s)+1; char *p=(char*)arena_alloc(a,n,1);
 if(p) memcpy(p,s,n);
 return p;
}
arena_mark_t arena_mark(const arena_t *a){
 arena_mark_t m={0,0}; if(a){m.used=a->used;m.alloc_count=a->alloc_count;} return m;
}
int arena_rewind(arena_t *a,arena_mark_t m){
 if(!a||m.used>a->used||m.alloc_count>a->alloc_count) return -1;
 a->used=m.used; a->alloc_count=m.alloc_count; return 0;
}
void arena_reset(arena_t *a){ if(a){a->used=0;a->alloc_count=0;} }
size_t arena_remaining(const arena_t *a){ return a?a->capacity-a->used:0; }
