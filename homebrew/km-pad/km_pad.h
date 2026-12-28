#ifndef KM_PAD_H
#define KM_PAD_H
#include <stdint.h>
/* Portable K&M -> DualSense mapping core. No PS5 headers, no injection.
   Injection (virtual pad creation/binding/feeding) is a separate seam:
   see payload_main.c and docs/ps5/KM-PAD-14.40.md. */
enum { KM_KEY_W=1<<0,KM_KEY_A=1<<1,KM_KEY_S=1<<2,KM_KEY_D=1<<3,
 KM_KEY_SPACE=1<<4,KM_KEY_SHIFT=1<<5,KM_KEY_CTRL=1<<6,KM_KEY_E=1<<7,
 KM_KEY_Q=1<<8,KM_KEY_R=1<<9,KM_KEY_F=1<<10,KM_KEY_ESC=1<<11,
 KM_KEY_ENTER=1<<12,KM_KEY_TAB=1<<13,KM_KEY_1=1<<14,KM_KEY_2=1<<15,
 KM_KEY_UP=1<<16,KM_KEY_DOWN=1<<17,KM_KEY_LEFT=1<<18,KM_KEY_RIGHT=1<<19,
 KM_KEY_WIN=1<<20 };
enum { KM_MOUSE_LEFT=1<<0,KM_MOUSE_RIGHT=1<<1,KM_MOUSE_MIDDLE=1<<2,
 KM_MOUSE_BACK=1<<3,KM_MOUSE_FWD=1<<4 };
/* ScePadData-compatible button bits (public PS4/PS5 layout) */
enum { KM_BTN_L3=0x00000002,KM_BTN_R3=0x00000004,KM_BTN_OPTIONS=0x00000008,
 KM_BTN_UP=0x00000010,KM_BTN_RIGHT=0x00000020,KM_BTN_DOWN=0x00000040,
 KM_BTN_LEFT=0x00000080,KM_BTN_L2=0x00000100,KM_BTN_R2=0x00000200,
 KM_BTN_L1=0x00000400,KM_BTN_R1=0x00000800,KM_BTN_TRIANGLE=0x00001000,
 KM_BTN_CIRCLE=0x00002000,KM_BTN_CROSS=0x00004000,KM_BTN_SQUARE=0x00008000,
 KM_BTN_PS=0x00010000,KM_BTN_TOUCH=0x00100000 };
typedef struct { uint32_t keys, mouse_buttons; int32_t mouse_dx, mouse_dy, wheel; } km_input;
typedef struct { uint8_t lx,ly,rx,ry,l2,r2; uint32_t buttons; } km_pad;
typedef struct { float rx, ry; } km_state; /* smoothed right stick, -1..1 */
typedef struct { float sensitivity; float decay; int invert_y; } km_config;
void km_default_config(km_config *c);
void km_map(const km_config *c, km_state *s, const km_input *in, km_pad *out);
#endif
