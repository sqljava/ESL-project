#include "nrf.h"
#include "nrf_drv_clock.h"
#include "app_timer.h"
#include "app_error.h"
#include "button.h"
#include "led.h"
#include "hsv.h"

extern uint32_t __isr_vector;

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    APP_ERROR_CHECK(nrf_drv_clock_init());

    nrf_drv_clock_lfclk_request(NULL);

    APP_ERROR_CHECK(app_timer_init());

    if (!leds_init())
    {
        APP_ERROR_CHECK(NRF_ERROR_INTERNAL);
    }

    if (!button_init())
    {
        APP_ERROR_CHECK(NRF_ERROR_INTERNAL);
    }

    float hue = 25.2f;

    led_set_rgb(hsv_to_rgb(hue, 100.0f, 100.0f));

    while (1)
    {
        if (button_double_clicked())
        {
            hue += 60.0f;

            if (hue >= 360.0f)
            {
                hue -= 360.0f;
            }

            led_set_rgb(
                hsv_to_rgb(hue, 100.0f, 100.0f)
            );
        }

        __disable_irq();

        __DSB();
        __WFI();

        __enable_irq();
    }
}