#include <stdbool.h>
#include <stdint.h>
#include "color_picker.h"
#include "button.h"
#include "app_timer.h"
#include "app_error.h"
#include "led.h"
#include "hsv.h"
#include "nrf_log.h"
#include "storage.h"

#define HOLD_MS       300U
#define UPDATE_MS      50U
#define HUE_BLINK_MS  500U
#define SAT_BLINK_MS  100U

APP_TIMER_DEF(m_adjustment_timer);
APP_TIMER_DEF(m_indicator_timer);

static volatile bool adjustment_due;
static volatile bool indicator_due;

static input_mode_t current_mode = MODE_IDLE;

static float hue = 25.2f;
static float saturation = 100.0f;
static float brightness = 100.0f;

static bool indicator_on;
static bool saturation_increasing;
static bool brightness_increasing;
static bool adjustment_active;

static void adjustment_handler(void *p_context)
{
    (void)p_context;
    adjustment_due = true;
}

static void indicator_handler(void *p_context)
{
    (void)p_context;
    indicator_due = true;
}

static bool take_event(volatile bool *event)
{
    uint32_t primask = __get_PRIMASK();

    __disable_irq();

    bool result = *event;
    *event = false;

    __set_PRIMASK(primask);

    return result;
}

static void update_color(void)
{
    led_set_rgb(
        hsv_to_rgb(hue, saturation, brightness)
    );
}

static void adjust_percentage(float *value,
                              bool *increasing)
{
    if (*increasing)
    {
        *value += 1.0f;

        if (*value >= 100.0f)
        {
            *value = 100.0f;
            *increasing = false;
        }
    }
    else
    {
        *value -= 1.0f;

        if (*value <= 0.0f)
        {
            *value = 0.0f;
            *increasing = true;
        }
    }
}

static void adjust_color(void)
{
    switch (current_mode)
    {
        case MODE_HUE:
            hue += 2.0f;

            if (hue >= 360.0f)
            {
                hue -= 360.0f;
            }
            break;

        case MODE_SATURATION:
            adjust_percentage(
                &saturation,
                &saturation_increasing
            );
            break;

        case MODE_BRIGHTNESS:
            adjust_percentage(
                &brightness,
                &brightness_increasing
            );
            break;

        case MODE_IDLE:
            return;
    }

    update_color();

    NRF_LOG_INFO("HSV: H=%u S=%u V=%u",
                 (uint32_t)hue,
                 (uint32_t)saturation,
                 (uint32_t)brightness);
}

static void indicator_init(void)
{
    APP_ERROR_CHECK(
        app_timer_stop(m_indicator_timer)
    );

    indicator_due = false;
    indicator_on = false;

    switch (current_mode)
    {
        case MODE_IDLE:
            break;

        case MODE_HUE:
            APP_ERROR_CHECK(
                app_timer_start(
                    m_indicator_timer,
                    APP_TIMER_TICKS(HUE_BLINK_MS),
                    NULL
                )
            );
            break;

        case MODE_SATURATION:
            APP_ERROR_CHECK(
                app_timer_start(
                    m_indicator_timer,
                    APP_TIMER_TICKS(SAT_BLINK_MS),
                    NULL
                )
            );
            break;

        case MODE_BRIGHTNESS:
            indicator_on = true;
            break;
    }

    led_set_indicator(indicator_on);
}

static void indicator_process(void)
{
    if (!take_event(&indicator_due))
    {
        return;
    }

    if (current_mode == MODE_HUE ||
        current_mode == MODE_SATURATION)
    {
        indicator_on = !indicator_on;
        led_set_indicator(indicator_on);
    }
}

static void change_mode(void)
{
    current_mode =
        (input_mode_t)((current_mode + 1) % 4);

    APP_ERROR_CHECK(
        app_timer_stop(m_adjustment_timer)
    );

    adjustment_due = false;
    adjustment_active = false;

    indicator_init();

    if (current_mode == MODE_IDLE)
    {
        if (storage_save(hue, saturation, brightness))
        {
            NRF_LOG_INFO("Color saved");
        }
        else
        {
            NRF_LOG_ERROR("Failed to save color");
        }
    }

    switch (current_mode)
    {
        case MODE_IDLE:
            NRF_LOG_INFO("Mode: IDLE");
            break;
    
        case MODE_HUE:
            NRF_LOG_INFO("Mode: HUE");
            break;
    
        case MODE_SATURATION:
            NRF_LOG_INFO("Mode: SATURATION");
            break;
    
        case MODE_BRIGHTNESS:
            NRF_LOG_INFO("Mode: BRIGHTNESS");
            break;
    }
}

static void adjustment_process(void)
{
    if (!button_is_pressed() ||
        current_mode == MODE_IDLE)
    {
        if (adjustment_active)
        {
            APP_ERROR_CHECK(
                app_timer_stop(m_adjustment_timer)
            );

            adjustment_active = false;
            adjustment_due = false;
        }

        return;
    }

    if (!adjustment_active)
    {
        adjustment_active = true;
        adjustment_due = false;

        APP_ERROR_CHECK(
            app_timer_start(
                m_adjustment_timer,
                APP_TIMER_TICKS(HOLD_MS),
                NULL
            )
        );

        return;
    }

    if (take_event(&adjustment_due))
    {
        adjust_color();

        APP_ERROR_CHECK(
            app_timer_start(
                m_adjustment_timer,
                APP_TIMER_TICKS(UPDATE_MS),
                NULL
            )
        );
    }
}

void color_picker_init(void)
{
    APP_ERROR_CHECK(
        app_timer_create(
            &m_adjustment_timer,
            APP_TIMER_MODE_SINGLE_SHOT,
            adjustment_handler
        )
    );

    APP_ERROR_CHECK(
        app_timer_create(
            &m_indicator_timer,
            APP_TIMER_MODE_REPEATED,
            indicator_handler
        )
    );

    if (storage_load(&hue, &saturation, &brightness))
    {
        NRF_LOG_INFO("Saved color loaded");
    }
    else
    {
        NRF_LOG_INFO("Using default color");
    }

    NRF_LOG_INFO("Initial HSV: H=%u S=%u V=%u",
             (uint32_t)hue,
             (uint32_t)saturation,
             (uint32_t)brightness);

    update_color();
    indicator_init();
}

void color_picker_process(void)
{
    if (button_double_clicked())
    {
        change_mode();
    }

    indicator_process();
    adjustment_process();
}

rgb_color_t color_picker_set_hsv(float h, float s, float v)
{
    hue = (h == 360.0f) ? 0.0f : h;
    saturation = s;
    brightness = v;

    rgb_color_t rgb =
        hsv_to_rgb(hue, saturation, brightness);

    led_set_rgb(rgb);

    return rgb;
}

void color_picker_set_rgb(rgb_color_t rgb)
{
    rgb_to_hsv(rgb, &hue, &saturation, &brightness);

    led_set_rgb(rgb);
}
