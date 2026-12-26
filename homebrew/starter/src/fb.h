#ifndef MINI_PS5_FB_H
#define MINI_PS5_FB_H
#include <stddef.h>
#include <stdint.h>
/* Caller-owned RGBA8888 framebuffer. No platform calls: a future
   platform layer presents these pixels; tests inspect them directly. */
typedef struct { uint32_t *pixels; int width; int height; int stride; } fb_t;
#define FB_RGBA(r,g,b,a) ((uint32_t)(r)|((uint32_t)(g)<<8)|((uint32_t)(b)<<16)|((uint32_t)(a)<<24))
int fb_init(fb_t *fb, uint32_t *pixels, int width, int height);
void fb_clear(fb_t *fb, uint32_t colour);
int fb_set_pixel(fb_t *fb, int x, int y, uint32_t colour);
uint32_t fb_get_pixel(const fb_t *fb, int x, int y);
void fb_fill_rect(fb_t *fb, int x, int y, int w, int h, uint32_t colour);
/* 5x7 bitmap text, integer scale >=1. Supports A-Z, 0-9 and basic
   punctuation; lowercase is uppercased, unknown glyphs render as '?'.
   Returns pixel width drawn, or -1 on invalid input. */
int fb_draw_text(fb_t *fb, int x, int y, const char *text, uint32_t colour, int scale);
int fb_text_width(const char *text, int scale);
uint32_t fb_checksum(const fb_t *fb);
#endif
