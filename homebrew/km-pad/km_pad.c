#include "km_pad.h"
static float clampf(float v){return v<-1?-1:v>1?1:v;}
static uint8_t axis(float v){int n=(int)(clampf(v)*127.0f)+128;return (uint8_t)(n<0?0:n>255?255:n);}
void km_default_config(km_config*c){c->sensitivity=0.012f;c->decay=0.55f;c->invert_y=0;}
void km_map(const km_config*c,km_state*s,const km_input*in,km_pad*out){
 float lx=((in->keys&KM_KEY_D)?1:0)-((in->keys&KM_KEY_A)?1:0);
 float ly=((in->keys&KM_KEY_S)?1:0)-((in->keys&KM_KEY_W)?1:0);
 if(lx&&ly){lx*=0.7071f;ly*=0.7071f;}
 /* mouse velocity -> right stick with decay so aim stops when mouse stops */
 s->rx=clampf(s->rx*c->decay + in->mouse_dx*c->sensitivity);
 s->ry=clampf(s->ry*c->decay + in->mouse_dy*c->sensitivity*(c->invert_y?-1:1));
 out->lx=axis(lx);out->ly=axis(ly);out->rx=axis(s->rx);out->ry=axis(s->ry);
 out->l2=(in->mouse_buttons&KM_MOUSE_RIGHT)?255:0;
 out->r2=(in->mouse_buttons&KM_MOUSE_LEFT)?255:0;
 uint32_t b=0;
 if(in->keys&KM_KEY_SPACE)b|=KM_BTN_CROSS;
 if(in->keys&KM_KEY_CTRL)b|=KM_BTN_CIRCLE;
 if(in->keys&KM_KEY_E)b|=KM_BTN_SQUARE;
 if(in->keys&KM_KEY_R)b|=KM_BTN_TRIANGLE;
 if(in->keys&KM_KEY_Q)b|=KM_BTN_L1;
 if(in->keys&KM_KEY_F)b|=KM_BTN_R1;
 if(in->keys&KM_KEY_SHIFT)b|=KM_BTN_L3;
 if(in->mouse_buttons&KM_MOUSE_MIDDLE)b|=KM_BTN_R3;
 if(in->mouse_buttons&KM_MOUSE_BACK)b|=KM_BTN_L1;
 if(in->mouse_buttons&KM_MOUSE_FWD)b|=KM_BTN_R1;
 if(in->keys&KM_KEY_ESC)b|=KM_BTN_OPTIONS;
 if(in->keys&KM_KEY_ENTER)b|=KM_BTN_CROSS;
 if(in->keys&KM_KEY_TAB)b|=KM_BTN_TOUCH;
 if(in->keys&KM_KEY_WIN)b|=KM_BTN_PS;
 if(in->keys&KM_KEY_UP)b|=KM_BTN_UP;
 if(in->keys&KM_KEY_DOWN)b|=KM_BTN_DOWN;
 if(in->keys&KM_KEY_LEFT)b|=KM_BTN_LEFT;
 if(in->keys&KM_KEY_RIGHT)b|=KM_BTN_RIGHT;
 if(in->wheel>0)b|=KM_BTN_R1;
 if(in->wheel<0)b|=KM_BTN_L1;
 if(out->l2)b|=KM_BTN_L2;
 if(out->r2)b|=KM_BTN_R2;
 out->buttons=b;
}
