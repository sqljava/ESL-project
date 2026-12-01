#include <stdbool.h>
#include <stdint.h>
#include "nrf.h"
#include "nrf_delay.h"
#include "led.h"
#include "button.h"
#include "sequence.h"

extern uint32_t __isr_vector;

int main(void)
{
    /* Relocate the interrupt vector table. */
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    if (!leds_init() || !button_init())
    {
        while (true) {}
    }

    while (true)
    {
        nrf_delay_ms(10);
        sequence_tick();
    }
}