#include "log.h"
#include <stdarg.h>
#include <stdio.h>
void logger_init(logger_t *log, log_level_t min_level, log_sink_fn sink, void *user){
 if(!log) return;
 log->min_level=min_level; log->sink=sink?sink:log_sink_stderr; log->user=user;
}
const char *log_level_name(log_level_t level){
 switch(level){case LOG_DEBUG:return "DEBUG";case LOG_INFO:return "INFO";case LOG_WARN:return "WARN";case LOG_ERROR:return "ERROR";default:return "OFF";}
}
int logger_write(logger_t *log, log_level_t level, const char *fmt, ...){
 if(!log||!fmt||level<log->min_level||level>=LOG_OFF) return 0;
 char buf[256]; va_list ap; va_start(ap,fmt); int n=vsnprintf(buf,sizeof buf,fmt,ap); va_end(ap);
 if(n<0) return 0;
 log->sink(level,buf,log->user); return 1;
}
void log_sink_stderr(log_level_t level, const char *message, void *user){
 (void)user; fprintf(stderr,"[%s] %s\n",log_level_name(level),message?message:"");
}
