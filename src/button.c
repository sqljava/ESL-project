#include "button.h"
#include "timer.h"
#include "nrf_gpio.h"
#include "nrfx_gpiote.h"
#include "nrf_log.h"

#define BUTTON_PIN NRF_GPIO_PIN_MAP(1, 6)
#define DEBOUNCE_MS 30U
#define DOUBLE_CLICK_MS 300U
#define MAX_CLICK_MS 250U

static bool stable_pressed;
static bool first_click_pending;
static bool double_clicked;

static uint32_t press_time;

static void button_event_handler(
    nrfx_gpiote_pin_t pin,
    nrf_gpiote_polarity_t action)
{
    (void)pin;
    (void)action;

    timer_start(TIMER_DEBOUNCE, DEBOUNCE_MS);
}

bool button_init(void)
{
    if (nrfx_gpiote_init() != NRFX_SUCCESS)
    {
        return false;
    }

    nrfx_gpiote_in_config_t config =
        NRFX_GPIOTE_CONFIG_IN_SENSE_TOGGLE(true);

    config.pull = NRF_GPIO_PIN_PULLUP;

    if (nrfx_gpiote_in_init(
            BUTTON_PIN,
            &config,
            button_event_handler) != NRFX_SUCCESS)
    {
        return false;
    }

    stable_pressed =
        (nrf_gpio_pin_read(BUTTON_PIN) == 0);

    first_click_pending = false;
    double_clicked = false;
    press_time = NRF_RTC1->COUNTER;

    nrfx_gpiote_in_event_enable(BUTTON_PIN, true);

    return true;
}

void button_process(void)
{
    if (timer_expired(TIMER_DOUBLE_CLICK))
    {
        first_click_pending = false;
    }

    if (!timer_expired(TIMER_DEBOUNCE))
    {
        return;
    }

    bool pressed =
        (nrf_gpio_pin_read(BUTTON_PIN) == 0);

    if (pressed == stable_pressed)
    {
        return;
    }

    stable_pressed = pressed;

    if (pressed)
    {
        NRF_LOG_DEBUG("Button pressed");
    }
    else
    {
        NRF_LOG_DEBUG("Button released");
    }

    if (pressed)
    {
        press_time = NRF_RTC1->COUNTER;
        return;
    }

    uint32_t duration =
        (NRF_RTC1->COUNTER - press_time)
        & 0xFFFFFFU;

    if (duration > (32768U * MAX_CLICK_MS / 1000U))
    {
        first_click_pending = false;
        timer_stop(TIMER_DOUBLE_CLICK);
        return;
    }

    if (first_click_pending)
    {
        first_click_pending = false;
        timer_stop(TIMER_DOUBLE_CLICK);

        double_clicked = true;

        NRF_LOG_DEBUG("Double-click detected");
    }
    else
    {
        first_click_pending = true;

        timer_start(
            TIMER_DOUBLE_CLICK,
            DOUBLE_CLICK_MS);
    }
}

bool button_double_clicked(void)
{
    bool result = double_clicked;

    double_clicked = false;

    return result;
}

bool button_is_pressed(void)
{
    return stable_pressed;
}