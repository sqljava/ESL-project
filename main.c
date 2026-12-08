#include "nrf.h"
#include "nrf_gpio.h"
#include "nrf_drv_clock.h"
#include "app_timer.h"
#include "app_error.h"
#include "button.h"

extern uint32_t __isr_vector;

#define LED_PIN NRF_GPIO_PIN_MAP(0, 6)

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    nrf_gpio_pin_set(LED_PIN);
    nrf_gpio_cfg_output(LED_PIN);

    APP_ERROR_CHECK(nrf_drv_clock_init());

    nrf_drv_clock_lfclk_request(NULL);

    APP_ERROR_CHECK(app_timer_init());

    if (!button_init())
    {
        APP_ERROR_CHECK(NRF_ERROR_INTERNAL);
    }

    while (1)
    {
        __disable_irq();

        if (button_double_clicked())
        {
            nrf_gpio_pin_toggle(LED_PIN);
        }

        __DSB();
        __WFI();

        __enable_irq();
    }
}