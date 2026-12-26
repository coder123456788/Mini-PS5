#include "input.h"
#include <string.h>
void input_init(input_t *input){ if(input) memset(input,0,sizeof *input); }
void input_update(input_t *input,input_state_t raw){ if(!input) return; input->previous=input->current; input->current=raw; }
int input_down(const input_t *input,input_button_t b){ return input&&(input->current.buttons&(uint32_t)b)!=0; }
int input_pressed(const input_t *input,input_button_t b){ return input&&input_down(input,b)&&!(input->previous.buttons&(uint32_t)b); }
int input_released(const input_t *input,input_button_t b){ return input&&!input_down(input,b)&&(input->previous.buttons&(uint32_t)b)!=0; }
float input_axis_normalised(int16_t value,int16_t deadzone){
 int v=value, d=deadzone<0?0:deadzone; if(v>=-d&&v<=d) return 0.0f;
 float f=(float)v/32767.0f; if(f>1.0f)f=1.0f; if(f<-1.0f)f=-1.0f; return f;
}
