#include <stdbool.h>
#include <stdint.h>
#include "nrf.h"
#include "timer.h"
#include "led.h"
#include "button.h"
#include "color_picker.h"
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"
#include "nrf_log_backend_usb.h"
#include "app_error.h"

extern uint32_t __isr_vector;

static void logs_init(void)
{
    ret_code_t ret = NRF_LOG_INIT(NULL);
    APP_ERROR_CHECK(ret);

    NRF_LOG_DEFAULT_BACKENDS_INIT();
}

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    timers_init();

    logs_init();

    NRF_LOG_INFO("Workshop 5 started");

    if (!leds_init() || !button_init())
    {
        while (true) {}
    }

    color_picker_init();

    SCB->SCR |= SCB_SCR_SEVONPEND_Msk;
    
    while (true)
    {
        button_process();
        color_picker_process();

        LOG_BACKEND_USB_PROCESS();

        if (!NRF_LOG_PROCESS())
        {
            __disable_irq();

            if (!timers_pending())
            {
                __DSB();
                __WFE();
            }

            __enable_irq();
        }
    }
}