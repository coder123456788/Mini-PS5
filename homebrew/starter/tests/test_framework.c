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

static int read_file(const char *path,char *buf,size_t cap){
 FILE *fp=fopen(path,"r"); if(!fp) return -1;
 size_t n=fread(buf,1,cap-1,fp); fclose(fp); buf[n]='\0'; return (int)n;
}
static int file_exists(const char *path){
 FILE *fp=fopen(path,"r"); if(!fp) return 0; fclose(fp); return 1;
}
static void write_file(const char *path,const char *text){
 FILE *fp=fopen(path,"w"); assert(fp); fputs(text,fp); fclose(fp);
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

 /* file logging sink + rotation ("[INFO] aaaa\n" is 12 bytes) */
 const char *logpath="test_boot.log";
 remove(logpath); remove("test_boot.log.1"); remove("test_boot.log.2");
 log_file_sink_t fsink;
 assert(log_file_sink_open(&fsink,"no_such_dir_xyz/boot.log",100,2)==-1);
 log_file_sink_close(&fsink); /* safe after failed open */
 assert(log_file_sink_open(&fsink,logpath,25,2)==0);
 logger_t flog; logger_init(&flog,LOG_DEBUG,log_sink_file,&fsink);
 assert(logger_write(&flog,LOG_INFO,"aaaa")==1);
 assert(logger_write(&flog,LOG_INFO,"bbbb")==1); /* 24 bytes, no rotation yet */
 assert(!file_exists("test_boot.log.1"));
 assert(logger_write(&flog,LOG_INFO,"cccc")==1); /* would exceed 25: rotate */
 char contents[512];
 assert(read_file("test_boot.log.1",contents,sizeof contents)>0);
 assert(strstr(contents,"aaaa") && strstr(contents,"bbbb") && !strstr(contents,"cccc"));
 assert(read_file(logpath,contents,sizeof contents)>0);
 assert(strstr(contents,"[INFO] cccc") && !strstr(contents,"aaaa"));
 assert(logger_write(&flog,LOG_INFO,"dddd")==1);
 assert(logger_write(&flog,LOG_INFO,"eeee")==1); /* rotate again */
 assert(read_file("test_boot.log.2",contents,sizeof contents)>0);
 assert(strstr(contents,"aaaa")); /* oldest kept in .2 */
 assert(read_file("test_boot.log.1",contents,sizeof contents)>0);
 assert(strstr(contents,"cccc") && strstr(contents,"dddd"));
 assert(read_file(logpath,contents,sizeof contents)>0);
 assert(strstr(contents,"eeee") && !strstr(contents,"cccc"));
 log_file_sink_close(&fsink);
 log_sink_file(LOG_INFO,"dropped, sink closed",NULL); /* must not crash */
 /* append counts existing bytes; backups=0 truncates on rotation */
 assert(log_file_sink_open(&fsink,logpath,20,0)==0);
 assert(fsink.bytes_written==12); /* "[INFO] eeee\n" from before */
 logger_init(&flog,LOG_DEBUG,log_sink_file,&fsink);
 assert(logger_write(&flog,LOG_INFO,"ffff")==1); /* 12+12 > 20: truncate */
 log_file_sink_close(&fsink);
 assert(read_file(logpath,contents,sizeof contents)>0);
 assert(strstr(contents,"ffff") && !strstr(contents,"eeee"));
 remove(logpath); remove("test_boot.log.1"); remove("test_boot.log.2");

 /* config from disk + missing-file fallback */
 const char *cfgpath="test_config.cfg";
 write_file(cfgpath,"# from disk\nwidth=1920\ntitle=Disk Config\n");
 config_t disk; config_init(&disk);
 assert(config_parse(&disk,"width=320\nheight=180\n")==2);
 assert(config_load_file(&disk,cfgpath)==2);
 assert(config_get_int(&disk,"width",0)==1920); /* file overrides */
 assert(config_get_int(&disk,"height",0)==180); /* existing kept */
 assert(strcmp(config_get(&disk,"title","?"),"Disk Config")==0);
 config_t missing; config_init(&missing);
 assert(config_load_file(&missing,"no_such_config_xyz.cfg")==-1);
 assert(missing.count==0); /* untouched on missing file */
 assert(config_load_file(&missing,NULL)==-1);
 assert(config_load_file_or_defaults(&missing,"no_such_config_xyz.cfg",
        "width=640\nvsync=false\n")==2);
 assert(config_get_int(&missing,"width",0)==640);
 assert(config_get_bool(&missing,"vsync",1)==0);
 /* a present-but-broken config is an error, not silently defaulted */
 write_file(cfgpath,"this line has no equals\n");
 config_t broken; config_init(&broken);
 assert(config_load_file(&broken,cfgpath)==-2);
 assert(config_load_file_or_defaults(&broken,cfgpath,"width=1\n")==-2);
 remove(cfgpath);
 puts("framework tests passed");
 return 0;
}
