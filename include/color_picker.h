#ifndef COLOR_PICKER_H
#define COLOR_PICKER_H

#include "hsv.h"

typedef enum
{
    MODE_IDLE = 0,
    MODE_HUE,
    MODE_SATURATION,
    MODE_BRIGHTNESS
} input_mode_t;

void color_picker_init(void);
void color_picker_process(void);
rgb_color_t color_picker_set_hsv(float h, float s, float v);
void color_picker_set_rgb(rgb_color_t rgb);

#endif