#include "nrf.h"
#include "nrf_gpio.h"
#include "nrf_drv_clock.h"
#include "app_timer.h"
#include "app_error.h"
#include "nrfx_gpiote.h"
#include <stdbool.h>

extern uint32_t __isr_vector;

#define LED_PIN NRF_GPIO_PIN_MAP(0, 6)
#define BUTTON_PIN NRF_GPIO_PIN_MAP(1, 6)

APP_TIMER_DEF(m_debounce_timer);

static bool stable_pressed;

static void button_handler(
    nrfx_gpiote_pin_t pin,
    nrf_gpiote_polarity_t action)
{
    (void)pin;
    (void)action;

    ret_code_t err;

    err = app_timer_stop(m_debounce_timer);
    APP_ERROR_CHECK(err);

    err = app_timer_start(
        m_debounce_timer,
        APP_TIMER_TICKS(30),
        NULL
    );

    APP_ERROR_CHECK(err);
}

static void debounce_handler(void *p_context)
{
    (void)p_context;

    bool pressed;
    pressed = (
        nrf_gpio_pin_read(BUTTON_PIN) == 0
    );

    if (pressed == stable_pressed)
    {
        return;
    }
    else
    {
        stable_pressed = pressed;
    }

    if (stable_pressed)
    {
        nrf_gpio_pin_clear(LED_PIN);
    }
    else
    {
        nrf_gpio_pin_set(LED_PIN);
    }
}

int main(void)
{
    SCB->VTOR = (uint32_t)&__isr_vector;
    __DSB();
    __ISB();

    nrf_gpio_pin_set(LED_PIN);
    nrf_gpio_cfg_output(LED_PIN);

    ret_code_t err;

    err = nrf_drv_clock_init();
    APP_ERROR_CHECK(err);

    nrf_drv_clock_lfclk_request(NULL);

    err = app_timer_init();
    APP_ERROR_CHECK(err);

    err = app_timer_create(
        &m_debounce_timer,
        APP_TIMER_MODE_SINGLE_SHOT,
        debounce_handler
    );
    APP_ERROR_CHECK(err);

    err = nrfx_gpiote_init();
    APP_ERROR_CHECK(err);

    nrfx_gpiote_in_config_t config = {
        .sense = NRF_GPIOTE_POLARITY_TOGGLE,
        .pull = NRF_GPIO_PIN_PULLUP,
        .is_watcher = false,
        .hi_accuracy = true,
        .skip_gpio_setup = false
    };

    err = nrfx_gpiote_in_init(BUTTON_PIN, &config, button_handler);
    APP_ERROR_CHECK(err);

    stable_pressed = (
        nrf_gpio_pin_read(BUTTON_PIN) == 0
    );

    nrfx_gpiote_in_event_enable(BUTTON_PIN, true);

    while (1)
    {
        __WFI();
    }
}