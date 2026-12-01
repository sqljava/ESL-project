#ifndef BUTTON_H
#define BUTTON_H

#include <stdbool.h>

bool button_init(void);
void button_process(void);
bool button_double_clicked(void);
bool button_is_pressed(void);

#endif