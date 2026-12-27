#include "../src/arena.h"
#include "../src/diag.h"
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
int main(void){
 static unsigned char mem[256]; arena_t a; arena_init(&a,mem,sizeof mem);
 char *p=(char*)arena_alloc(&a,3,1); assert(p);
 uint64_t *q=(uint64_t*)arena_alloc(&a,8,8);
 assert(q&&((uintptr_t)q%8)==0); *q=42;
 int *z=(int*)arena_alloc_zero(&a,4,sizeof(int),4);
 assert(z&&z[0]==0&&z[3]==0);
 char *s=arena_strdup(&a,"mini-ps5"); assert(s&&!strcmp(s,"mini-ps5"));
 assert(a.alloc_count==4&&a.peak==a.used&&arena_remaining(&a)==256-a.used);
 arena_mark_t m=arena_mark(&a);
 assert(arena_alloc(&a,16,16));
 assert(arena_rewind(&a,m)==0&&a.used==m.used);
 assert(arena_alloc(&a,10000,8)==NULL&&a.failed_count==1);
 assert(arena_alloc(&a,8,3)==NULL); /* non-power-of-two alignment */
 assert(arena_alloc_zero(&a,SIZE_MAX/2,4,8)==NULL); /* overflow */
 arena_reset(&a); assert(a.used==0&&arena_alloc(&a,256,1));
 assert(arena_alloc(&a,1,1)==NULL);

 diag_entry_t store[3]; diag_t d; diag_init(&d,store,3);
 assert(diag_push(&d,DIAG_INFO,1,10,"boot")==0);
 assert(diag_push(&d,DIAG_WARN,2,-5,"warm")==0);
 assert(diag_push(&d,DIAG_ERROR,3,0,NULL)==0);
 assert(diag_push(&d,DIAG_INFO,4,99,"later")==0); /* overwrites oldest */
 assert(d.count==3&&d.dropped==1);
 assert(diag_get(&d,0)->seq==2&&diag_get(&d,2)->seq==4);
 assert(diag_get(&d,3)==NULL);
 assert(diag_push(&d,99,0,0,"x")==-1);
 char buf[512]; assert(diag_format(&d,buf,sizeof buf)>0);
 assert(strstr(buf,"dropped=1")&&strstr(buf,"later"));
 assert(!strcmp(diag_level_name(DIAG_ERROR),"error"));
 puts("test_arena_diag: all tests passed"); return 0;
}
