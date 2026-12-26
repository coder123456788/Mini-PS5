#include "app.h"
#include "config.h"
#include "fb.h"
#include "input.h"
#include "log.h"
#include "platform.h"
#include "hwinfo.h"
#include <stdio.h>
#include <string.h>
static uint32_t pixels[320*180];
/* Usage: mini-ps5-starter [config-file] [log-file]
   Config file is optional: a missing file falls back to built-in
   defaults. Log file is optional: when given, log lines also go to
   it (rotating at 64 KiB, keeping 3 backups). With no arguments the
   demo writes no files. */
int main(int argc,char **argv){
 logger_t log; logger_init(&log,LOG_INFO,NULL,NULL);
 log_file_sink_t file_sink;
 int have_file_sink=0;
 if(argc>2){
  if(log_file_sink_open(&file_sink,argv[2],64*1024,3)==0){
   have_file_sink=1;
  }else{
   logger_write(&log,LOG_WARN,"could not open log file %s, stderr only",argv[2]);
  }
 }
 config_t cfg; config_init(&cfg);
 const char *defaults="# Mini PS5 defaults\nwidth=320\nheight=180\nvsync=true\ntitle=Mini PS5\n";
 int parsed=argc>1?config_load_file_or_defaults(&cfg,argv[1],defaults)
                  :config_parse(&cfg,defaults);
 if(parsed<0){
  logger_write(&log,LOG_ERROR,"config load failed");
  if(have_file_sink) log_file_sink_close(&file_sink);
  return 1;
 }
 if(argc>1)
  logger_write(&log,LOG_INFO,"config: %d entries (file %s, defaults if missing)",
               parsed,argv[1]);
 app_info_t info; app_info_init(&info); info.firmware_major=14; info.firmware_minor=40;
 char buf[160];
 if(app_greeting(&info,buf,sizeof buf)<0) return 1;
 puts(buf);
 printf("target firmware 14.40: %s\n",app_is_target_firmware(&info)?"yes":"no");
 printf("config: %dx%d vsync=%s title=%s\n",config_get_int(&cfg,"width",0),
        config_get_int(&cfg,"height",0),config_get_bool(&cfg,"vsync",0)?"on":"off",
        config_get(&cfg,"title","?"));
 input_t input; input_init(&input);
 input_state_t raw={INPUT_CONFIRM,12000,-4000}; input_update(&input,raw);
 printf("input: confirm pressed=%s axis_x=%.2f\n",
        input_pressed(&input,INPUT_CONFIRM)?"yes":"no",
        (double)input_axis_normalised(raw.axis_x,4000));
 fb_t fb;
 if(fb_init(&fb,pixels,320,180)!=0) return 1;
 fb_clear(&fb,FB_RGBA(8,12,24,255));
 fb_draw_text(&fb,16,16,"MINI PS5",FB_RGBA(255,255,255,255),3);
 fb_draw_text(&fb,16,48,"OFF-CONSOLE",FB_RGBA(120,200,255,255),2);
 printf("framebuffer: 320x180 checksum=%08x\n",fb_checksum(&fb));
 printf("host platform: %s, firmware query: %s\n",platform_name(platform_detect()),
        platform_firmware_query().known?"known":"unknown (stub)");
 /* Measured host info (PC or PS4 Linux; the report's host_class
    line says which) and documented PS5 spec are separate reports
    with separate sources; neither implies the other. */
 host_hwinfo_t host;
 char report[1024];
 if(hwinfo_host_query(&host)==0&&
    hwinfo_host_format_report(&host,report,sizeof report)>0)
  printf("host hardware report (host-measured):\n%s",report);
 else
  printf("host hardware report: unavailable\n");
 hwinfo_t hw; hwinfo_ps5_slim_documented(&hw);
 if(hwinfo_format_report(&hw,report,sizeof report)>0)
  printf("PS5 hardware report (documented spec):\n%s",report);
 logger_write(&log,LOG_INFO,"framework demo complete");
 if(have_file_sink){
  logger_t file_log; logger_init(&file_log,LOG_INFO,log_sink_file,&file_sink);
  logger_write(&file_log,LOG_INFO,"framework demo complete");
  log_file_sink_close(&file_sink);
 }
 return 0;
}
