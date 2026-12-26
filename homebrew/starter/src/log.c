#include "log.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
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

/* ---- file sink with rotation ---- */
int log_file_sink_open(log_file_sink_t *sink,const char *path,long max_bytes,int backups){
 if(!sink) return -1;
 memset(sink,0,sizeof *sink);
 if(!path||!*path||strlen(path)>=sizeof sink->path) return -1;
 strcpy(sink->path,path);
 sink->max_bytes=max_bytes;
 if(backups<0) backups=0;
 if(backups>LOG_FILE_MAX_BACKUPS) backups=LOG_FILE_MAX_BACKUPS;
 sink->backups=backups;
 sink->fp=fopen(path,"a");
 if(!sink->fp){ sink->path[0]='\0'; return -1; }
 /* Existing content counts towards the rotation budget. */
 if(fseek(sink->fp,0,SEEK_END)==0){
  long size=ftell(sink->fp);
  sink->bytes_written=size>0?size:0;
 }
 return 0;
}
void log_file_sink_close(log_file_sink_t *sink){
 if(!sink) return;
 if(sink->fp) fclose(sink->fp);
 sink->fp=NULL;
 sink->bytes_written=0;
}
/* "path.N" into buf; N==0 means path itself. Returns 0 ok. */
static int rotated_path(const log_file_sink_t *sink,int n,char *buf,size_t cap){
 int w=n==0?snprintf(buf,cap,"%s",sink->path)
           :snprintf(buf,cap,"%s.%d",sink->path,n);
 return (w<0||(size_t)w>=cap)?-1:0;
}
static void log_file_sink_rotate(log_file_sink_t *sink){
 char src[LOG_FILE_PATH_MAX+8],dst[LOG_FILE_PATH_MAX+8];
 fclose(sink->fp);
 sink->fp=NULL;
 if(sink->backups>0){
  /* Shift path.(k-1) -> path.k, oldest first deleted. remove()
     before rename() because Windows rename will not overwrite. */
  for(int k=sink->backups;k>=1;k--){
   if(rotated_path(sink,k-1,src,sizeof src)!=0) continue;
   if(rotated_path(sink,k,dst,sizeof dst)!=0) continue;
   remove(dst);
   rename(src,dst); /* missing src is fine */
  }
 }
 sink->fp=fopen(sink->path,"w"); /* fresh/truncated log */
 sink->bytes_written=0;
}
void log_sink_file(log_level_t level,const char *message,void *user){
 log_file_sink_t *sink=(log_file_sink_t*)user;
 if(!sink||!sink->fp) return;
 char line[320];
 int n=snprintf(line,sizeof line,"[%s] %s\n",log_level_name(level),
                message?message:"");
 if(n<0) return;
 if((size_t)n>=sizeof line) n=(int)sizeof line-1;
 if(sink->max_bytes>0&&sink->bytes_written>0&&
    sink->bytes_written+n>sink->max_bytes){
  log_file_sink_rotate(sink);
  if(!sink->fp) return; /* rotation failed to reopen: drop, never crash */
 }
 if(fwrite(line,1,(size_t)n,sink->fp)==(size_t)n)
  sink->bytes_written+=n;
 fflush(sink->fp); /* boot logs must survive a crash */
}
