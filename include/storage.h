#ifndef STORAGE_H
#define STORAGE_H

#include <stdbool.h>

bool storage_load(float *h, float *s, float *v);

bool storage_save(float h, float s, float v);

#endif