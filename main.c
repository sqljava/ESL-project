#include <stdbool.h>
#include <stdint.h>
#include "nrf.h"
#include "timer.h"
#include "led.h"
#include "button.h"
#include "color_picker.h"

extern uint32_t __isr_vector;

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    timers_init();

    if (!leds_init() || !button_init())
    {
        while (true) {}
    }

    color_picker_init();

    while (true)
    {
        button_process();
        color_picker_process();

        __disable_irq();

        if (!timers_pending())
        {
            __DSB();
            __WFI();
        }

        __enable_irq();
    }
}