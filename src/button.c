#include "button.h"
#include "app_timer.h"
#include "app_error.h"
#include "nrf_gpio.h"
#include "nrfx_gpiote.h"
#include "nrf_log.h"

#define BUTTON_PIN NRF_GPIO_PIN_MAP(1, 6)

#define DEBOUNCE_MS     30U
#define DOUBLE_CLICK_MS 300U
#define MAX_CLICK_MS    250U

APP_TIMER_DEF(m_debounce_timer);
APP_TIMER_DEF(m_double_click_timer);

static volatile bool stable_pressed;
static bool first_click_pending;
static volatile bool double_clicked;

static uint32_t press_time;

static void double_click_handler(void *p_context)
{
    (void)p_context;

    first_click_pending = false;
}

static void debounce_handler(void *p_context)
{
    (void)p_context;

    bool pressed =
        (nrf_gpio_pin_read(BUTTON_PIN) == 0);

    if (pressed == stable_pressed)
    {
        return;
    }

    stable_pressed = pressed;

    if (pressed)
    {
        press_time = app_timer_cnt_get();

        NRF_LOG_DEBUG("Button pressed");

        return;
    }

    NRF_LOG_DEBUG("Button released");

    uint32_t duration = app_timer_cnt_diff_compute(
        app_timer_cnt_get(),
        press_time
    );

    if (duration > APP_TIMER_TICKS(MAX_CLICK_MS))
    {
        first_click_pending = false;

        APP_ERROR_CHECK(
            app_timer_stop(m_double_click_timer)
        );

        return;
    }

    if (first_click_pending)
    {
        first_click_pending = false;

        APP_ERROR_CHECK(
            app_timer_stop(m_double_click_timer)
        );

        double_clicked = true;

        NRF_LOG_DEBUG("Double-click detected");
    }
    else
    {
        first_click_pending = true;

        APP_ERROR_CHECK(
            app_timer_start(
                m_double_click_timer,
                APP_TIMER_TICKS(DOUBLE_CLICK_MS),
                NULL
            )
        );
    }
}

static void button_event_handler(
    nrfx_gpiote_pin_t pin,
    nrf_gpiote_polarity_t action)
{
    (void)pin;
    (void)action;

    APP_ERROR_CHECK(
        app_timer_stop(m_debounce_timer)
    );

    APP_ERROR_CHECK(
        app_timer_start(
            m_debounce_timer,
            APP_TIMER_TICKS(DEBOUNCE_MS),
            NULL
        )
    );
}

bool button_init(void)
{
    APP_ERROR_CHECK(
        app_timer_create(
            &m_debounce_timer,
            APP_TIMER_MODE_SINGLE_SHOT,
            debounce_handler
        )
    );

    APP_ERROR_CHECK(
        app_timer_create(
            &m_double_click_timer,
            APP_TIMER_MODE_SINGLE_SHOT,
            double_click_handler
        )
    );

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

    press_time = app_timer_cnt_get();

    nrfx_gpiote_in_event_enable(BUTTON_PIN, true);

    return true;
}

bool button_double_clicked(void)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    bool result = double_clicked;
    double_clicked = false;

    __set_PRIMASK(primask);

    return result;
}

bool button_is_pressed(void)
{
    return stable_pressed;
}