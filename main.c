#include "nrf.h"
#include "nrf_drv_clock.h"
#include "app_timer.h"
#include "app_error.h"

#include "button.h"
#include "led.h"
#include "color_picker.h"
#include "usb.h"
#include "cli.h"

#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"

extern uint32_t __isr_vector;

static void logs_init(void)
{
    APP_ERROR_CHECK(NRF_LOG_INIT(NULL));
    NRF_LOG_DEFAULT_BACKENDS_INIT();
}

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;

    __DSB();
    __ISB();

    APP_ERROR_CHECK(nrf_drv_clock_init());
    nrf_drv_clock_lfclk_request(NULL);

    APP_ERROR_CHECK(app_timer_init());

    usb_init();

    logs_init();

    #if ESTC_USB_CLI_ENABLED
        cli_init();
    #endif

    usb_start();

    NRF_LOG_INFO("Workshop 7 started");

    if (!leds_init())
    {
        APP_ERROR_CHECK(NRF_ERROR_INTERNAL);
    }

    if (!button_init())
    {
        APP_ERROR_CHECK(NRF_ERROR_INTERNAL);
    }

    color_picker_init();

    SCB->SCR |= SCB_SCR_SEVONPEND_Msk;

    while (1)
    {
        color_picker_process();
    
        usb_process();
    
        bool cli_busy = false;
    
    #if ESTC_USB_CLI_ENABLED
        cli_busy = cli_process();
    #endif
    
        bool log_busy = NRF_LOG_PROCESS();
    
        if (!cli_busy && !log_busy)
        {
            __DSB();
            __WFE();
        }
    }
}