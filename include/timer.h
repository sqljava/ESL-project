#ifndef TIMER_H
#define TIMER_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    TIMER_DEBOUNCE = 0,
    TIMER_DOUBLE_CLICK,
    TIMER_ADJUSTMENT,
    TIMER_INDICATOR
} timer_channel_t;

void timers_init(void);

void timer_start(timer_channel_t channel,
                 uint32_t milliseconds);

void timer_stop(timer_channel_t channel);

bool timer_expired(timer_channel_t channel);

bool timers_pending(void);

#endif