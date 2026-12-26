#ifndef MINI_PS5_INPUT_H
#define MINI_PS5_INPUT_H
#include <stdint.h>
typedef enum {
 INPUT_UP=1u<<0, INPUT_DOWN=1u<<1, INPUT_LEFT=1u<<2, INPUT_RIGHT=1u<<3,
 INPUT_CONFIRM=1u<<4, INPUT_CANCEL=1u<<5, INPUT_MENU=1u<<6, INPUT_PAUSE=1u<<7
} input_button_t;
typedef struct { uint32_t buttons; int16_t axis_x; int16_t axis_y; } input_state_t;
typedef struct { input_state_t current; input_state_t previous; } input_t;
void input_init(input_t *input);
/* Advance one frame with a platform-supplied raw state. */
void input_update(input_t *input, input_state_t raw);
int input_down(const input_t *input, input_button_t button);
int input_pressed(const input_t *input, input_button_t button);
int input_released(const input_t *input, input_button_t button);
/* Apply deadzone (0..32767) and normalise to -1..1. */
float input_axis_normalised(int16_t value, int16_t deadzone);
#endif
