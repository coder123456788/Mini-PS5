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
int main(void){
 logger_t log; logger_init(&log,LOG_INFO,NULL,NULL);
 config_t cfg; config_init(&cfg);
 if(config_parse(&cfg,"# Mini PS5 defaults\nwidth=320\nheight=180\nvsync=true\ntitle=Mini PS5\n")<0){
  logger_write(&log,LOG_ERROR,"config parse failed"); return 1;
 }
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
 hwinfo_t hw; hwinfo_ps5_slim_documented(&hw);
 char report[512];
 if(hwinfo_format_report(&hw,report,sizeof report)>0) printf("hardware report:\n%s",report);
 logger_write(&log,LOG_INFO,"framework demo complete");
 return 0;
}
