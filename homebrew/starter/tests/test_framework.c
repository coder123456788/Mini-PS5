#include "../src/config.h"
#include "../src/fb.h"
#include "../src/input.h"
#include "../src/log.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static int sink_count; static char sink_last[256];
static void sink(log_level_t level,const char *msg,void *user){
 (void)level;(void)user; sink_count++; snprintf(sink_last,sizeof sink_last,"%s",msg);
}
int main(void){
 /* logging */
 logger_t log; logger_init(&log,LOG_WARN,sink,NULL); sink_count=0;
 assert(logger_write(&log,LOG_INFO,"hidden")==0 && sink_count==0);
 assert(logger_write(&log,LOG_ERROR,"boom %d",42)==1 && sink_count==1);
 assert(strcmp(sink_last,"boom 42")==0);
 assert(strcmp(log_level_name(LOG_WARN),"WARN")==0);
 /* config */
 config_t cfg; config_init(&cfg);
 assert(config_parse(&cfg,"# c\n width = 1920 \nheight=1080\nvsync=yes\nname=Mini PS5\nempty=\nwidth=1280\n")==6);
 assert(config_get_int(&cfg,"width",0)==1280); /* last wins */
 assert(config_get_int(&cfg,"missing",7)==7);
 assert(config_get_bool(&cfg,"vsync",0)==1);
 assert(strcmp(config_get(&cfg,"name","?"),"Mini PS5")==0);
 assert(strcmp(config_get(&cfg,"empty","x"),"")==0);
 config_t bad; config_init(&bad); assert(config_parse(&bad,"no equals\n")==-1);
 /* input edges + deadzone */
 input_t in; input_init(&in);
 input_state_t a={INPUT_CONFIRM|INPUT_UP,100,0}; input_update(&in,a);
 assert(input_down(&in,INPUT_CONFIRM)&&input_pressed(&in,INPUT_CONFIRM));
 input_update(&in,a); assert(!input_pressed(&in,INPUT_CONFIRM));
 input_state_t b={0,32767,-32768}; input_update(&in,b);
 assert(input_released(&in,INPUT_CONFIRM));
 assert(input_axis_normalised(100,4000)==0.0f);
 assert(input_axis_normalised(32767,4000)>0.99f);
 assert(input_axis_normalised(-32768,0)<-0.99f);
 /* framebuffer + text */
 static uint32_t px[64*32]; fb_t fb;
 assert(fb_init(&fb,px,64,32)==0); assert(fb_init(&fb,NULL,64,32)==-1);
 fb_clear(&fb,FB_RGBA(0,0,0,255));
 assert(fb_set_pixel(&fb,1,2,FB_RGBA(255,0,0,255))==0);
 assert(fb_get_pixel(&fb,1,2)==FB_RGBA(255,0,0,255));
 assert(fb_set_pixel(&fb,-1,0,0)==-1 && fb_get_pixel(&fb,999,0)==0);
 fb_fill_rect(&fb,-4,-4,8,8,FB_RGBA(0,255,0,255)); /* clipped */
 assert(fb_get_pixel(&fb,0,0)==FB_RGBA(0,255,0,255));
 uint32_t before=fb_checksum(&fb);
 assert(fb_text_width("PS5",1)==17); assert(fb_text_width("",2)==0);
 assert(fb_draw_text(&fb,8,8,"PS5",FB_RGBA(255,255,255,255),1)==17);
 assert(fb_checksum(&fb)!=before);
 assert(fb_draw_text(&fb,0,0,NULL,0,1)==-1);
 puts("framework tests passed");
 return 0;
}
