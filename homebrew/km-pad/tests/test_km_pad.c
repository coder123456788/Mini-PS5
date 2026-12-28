#include "../km_pad.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
int main(void){km_config c;km_default_config(&c);km_state s={0,0};km_input in;km_pad o;
 memset(&in,0,sizeof in);km_map(&c,&s,&in,&o);
 assert(o.lx==128&&o.ly==128&&o.rx==128&&o.buttons==0);
 in.keys=KM_KEY_W|KM_KEY_D;km_map(&c,&s,&in,&o);assert(o.lx>200&&o.ly<60);
 memset(&in,0,sizeof in);in.mouse_dx=100;km_map(&c,&s,&in,&o);assert(o.rx==255);
 memset(&in,0,sizeof in);for(int i=0;i<30;i++)km_map(&c,&s,&in,&o);assert(o.rx>120&&o.rx<136);
 in.keys=KM_KEY_SPACE|KM_KEY_WIN;in.mouse_buttons=KM_MOUSE_LEFT|KM_MOUSE_RIGHT;km_map(&c,&s,&in,&o);
 assert(o.r2==255&&o.l2==255&&(o.buttons&KM_BTN_CROSS)&&(o.buttons&KM_BTN_PS)&&(o.buttons&KM_BTN_R2));
 memset(&in,0,sizeof in);in.keys=KM_KEY_UP;km_map(&c,&s,&in,&o);assert(o.buttons&KM_BTN_UP);
 puts("km-pad tests passed");return 0;}
