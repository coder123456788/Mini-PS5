#include "fb.h"
#include <ctype.h>
#include <string.h>
int fb_init(fb_t *fb,uint32_t *pixels,int width,int height){
 if(!fb||!pixels||width<=0||height<=0) return -1;
 fb->pixels=pixels; fb->width=width; fb->height=height; fb->stride=width; return 0;
}
void fb_clear(fb_t *fb,uint32_t colour){
 if(!fb||!fb->pixels) return;
 for(int y=0;y<fb->height;y++) for(int x=0;x<fb->width;x++) fb->pixels[y*fb->stride+x]=colour;
}
int fb_set_pixel(fb_t *fb,int x,int y,uint32_t colour){
 if(!fb||!fb->pixels||x<0||y<0||x>=fb->width||y>=fb->height) return -1;
 fb->pixels[y*fb->stride+x]=colour; return 0;
}
uint32_t fb_get_pixel(const fb_t *fb,int x,int y){
 if(!fb||!fb->pixels||x<0||y<0||x>=fb->width||y>=fb->height) return 0;
 return fb->pixels[y*fb->stride+x];
}
void fb_fill_rect(fb_t *fb,int x,int y,int w,int h,uint32_t colour){
 if(!fb) return;
 for(int yy=y;yy<y+h;yy++) for(int xx=x;xx<x+w;xx++) fb_set_pixel(fb,xx,yy,colour);
}
static const uint8_t *glyph(char c){
 c=(char)toupper((unsigned char)c);
 switch(c){
  case 'A': { static const uint8_t g[7]={14,17,17,31,17,17,17}; return g; }
  case 'B': { static const uint8_t g[7]={15,17,17,15,17,17,15}; return g; }
  case 'C': { static const uint8_t g[7]={14,17,1,1,1,17,14}; return g; }
  case 'D': { static const uint8_t g[7]={7,9,17,17,17,9,7}; return g; }
  case 'E': { static const uint8_t g[7]={31,1,1,15,1,1,31}; return g; }
  case 'F': { static const uint8_t g[7]={31,1,1,15,1,1,1}; return g; }
  case 'G': { static const uint8_t g[7]={14,17,1,29,17,17,30}; return g; }
  case 'H': { static const uint8_t g[7]={17,17,17,31,17,17,17}; return g; }
  case 'I': { static const uint8_t g[7]={14,4,4,4,4,4,14}; return g; }
  case 'J': { static const uint8_t g[7]={28,8,8,8,8,9,6}; return g; }
  case 'K': { static const uint8_t g[7]={17,9,5,3,5,9,17}; return g; }
  case 'L': { static const uint8_t g[7]={1,1,1,1,1,1,31}; return g; }
  case 'M': { static const uint8_t g[7]={17,27,21,21,17,17,17}; return g; }
  case 'N': { static const uint8_t g[7]={17,19,21,25,17,17,17}; return g; }
  case 'O': { static const uint8_t g[7]={14,17,17,17,17,17,14}; return g; }
  case 'P': { static const uint8_t g[7]={15,17,17,15,1,1,1}; return g; }
  case 'Q': { static const uint8_t g[7]={14,17,17,17,21,9,22}; return g; }
  case 'R': { static const uint8_t g[7]={15,17,17,15,5,9,17}; return g; }
  case 'S': { static const uint8_t g[7]={30,1,1,14,16,16,15}; return g; }
  case 'T': { static const uint8_t g[7]={31,4,4,4,4,4,4}; return g; }
  case 'U': { static const uint8_t g[7]={17,17,17,17,17,17,14}; return g; }
  case 'V': { static const uint8_t g[7]={17,17,17,17,17,10,4}; return g; }
  case 'W': { static const uint8_t g[7]={17,17,17,21,21,21,10}; return g; }
  case 'X': { static const uint8_t g[7]={17,10,4,4,4,10,17}; return g; }
  case 'Y': { static const uint8_t g[7]={17,10,4,4,4,4,4}; return g; }
  case 'Z': { static const uint8_t g[7]={31,16,8,4,2,1,31}; return g; }
  case '0': { static const uint8_t g[7]={14,17,25,21,19,17,14}; return g; }
  case '1': { static const uint8_t g[7]={4,6,4,4,4,4,14}; return g; }
  case '2': { static const uint8_t g[7]={14,17,16,8,4,2,31}; return g; }
  case '3': { static const uint8_t g[7]={31,8,4,8,16,17,14}; return g; }
  case '4': { static const uint8_t g[7]={8,12,10,9,31,8,8}; return g; }
  case '5': { static const uint8_t g[7]={31,1,15,16,16,17,14}; return g; }
  case '6': { static const uint8_t g[7]={12,2,1,15,17,17,14}; return g; }
  case '7': { static const uint8_t g[7]={31,16,8,4,2,2,2}; return g; }
  case '8': { static const uint8_t g[7]={14,17,17,14,17,17,14}; return g; }
  case '9': { static const uint8_t g[7]={14,17,17,30,16,8,6}; return g; }
  case ' ': { static const uint8_t g[7]={0,0,0,0,0,0,0}; return g; }
  case '.': { static const uint8_t g[7]={0,0,0,0,0,6,6}; return g; }
  case ':': { static const uint8_t g[7]={0,6,6,0,6,6,0}; return g; }
  case '-': { static const uint8_t g[7]={0,0,0,14,0,0,0}; return g; }
  case '/': { static const uint8_t g[7]={16,8,8,4,2,2,1}; return g; }
  case '!': { static const uint8_t g[7]={4,4,4,4,4,0,4}; return g; }
  case '?': { static const uint8_t g[7]={14,17,16,12,4,0,4}; return g; }
  case '_': { static const uint8_t g[7]={0,0,0,0,0,0,31}; return g; }
  case '+': { static const uint8_t g[7]={0,4,4,14,4,4,0}; return g; }
  default: return glyph('?');
 }
}
int fb_text_width(const char *text,int scale){
 if(!text||scale<1) return -1;
 size_t n=strlen(text);
 return n==0?0:(int)((n*6-1)*(size_t)scale);
}
int fb_draw_text(fb_t *fb,int x,int y,const char *text,uint32_t colour,int scale){
 if(!fb||!text||scale<1) return -1;
 int cx=x;
 for(const char *p=text;*p;p++,cx+=6*scale){
  const uint8_t *g=glyph(*p);
  for(int row=0;row<7;row++) for(int col=0;col<5;col++)
   if(g[row]&(1u<<col)) fb_fill_rect(fb,cx+col*scale,y+row*scale,scale,scale,colour);
 }
 return fb_text_width(text,scale);
}
uint32_t fb_checksum(const fb_t *fb){
 if(!fb||!fb->pixels) return 0;
 uint32_t h=2166136261u;
 for(int y=0;y<fb->height;y++) for(int x=0;x<fb->width;x++){ h^=fb->pixels[y*fb->stride+x]; h*=16777619u; }
 return h;
}
