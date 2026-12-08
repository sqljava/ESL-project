#include "nrf.h"
#include "nrf_drv_clock.h"
#include "app_timer.h"
#include "app_error.h"
#include "button.h"
#include "led.h"
#include "color_picker.h"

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

    color_picker_init();

    while (1)
    {
        color_picker_process();
    }
}