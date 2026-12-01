#include <stdbool.h>
#include <stdint.h>
#include "color_picker.h"
#include "button.h"
#include "timer.h"
#include "led.h"
#include "hsv.h"
#include "nrf_log.h"
#include "storage.h"

#define HOLD_MS 300U
#define UPDATE_MS 50U
#define HUE_BLINK_MS 500U
#define SAT_BLINK_MS 100U

static input_mode_t current_mode = MODE_IDLE;

static float hue = 25.2f;
static float saturation = 100.0f;
static float brightness = 100.0f;

static bool indicator_on = false;
static bool saturation_increasing = false;
static bool brightness_increasing = false;

static bool adjustment_active = false;

static void update_color(void)
{
    rgb_color_t color =
        hsv_to_rgb(hue, saturation, brightness);

    led_set_rgb(color);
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
                &saturation_increasing);
            break;

        case MODE_BRIGHTNESS:
            adjust_percentage(
                &brightness,
                &brightness_increasing);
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
    timer_stop(TIMER_INDICATOR);

    indicator_on = false;

    switch (current_mode)
    {
        case MODE_IDLE:
            break;

        case MODE_HUE:
            timer_start(
                TIMER_INDICATOR,
                HUE_BLINK_MS);
            break;

        case MODE_SATURATION:
            timer_start(
                TIMER_INDICATOR,
                SAT_BLINK_MS);
            break;

        case MODE_BRIGHTNESS:
            indicator_on = true;
            break;
    }

    led_set_indicator(indicator_on);
}

static void indicator_process(void)
{
    if (!timer_expired(TIMER_INDICATOR))
    {
        return;
    }

    uint32_t interval;

    if (current_mode == MODE_HUE)
    {
        interval = HUE_BLINK_MS;
    }
    else if (current_mode == MODE_SATURATION)
    {
        interval = SAT_BLINK_MS;
    }
    else
    {
        return;
    }

    indicator_on = !indicator_on;

    led_set_indicator(indicator_on);

    timer_start(TIMER_INDICATOR, interval);
}

static void change_mode(void)
{
    current_mode =
        (input_mode_t)((current_mode + 1) % 4);

    if (current_mode == MODE_IDLE)
    {
        if (storage_save(hue, saturation, brightness))
        {
            NRF_LOG_INFO("Color saved to flash");
        }
        else
        {
            NRF_LOG_ERROR("Color storage failed");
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

    timer_stop(TIMER_ADJUSTMENT);

    adjustment_active = false;

    indicator_init();
}

static void adjustment_process(void)
{
    if (!button_is_pressed() ||
        current_mode == MODE_IDLE)
    {
        if (adjustment_active)
        {
            timer_stop(TIMER_ADJUSTMENT);
            adjustment_active = false;
        }

        return;
    }

    if (!adjustment_active)
    {
        adjustment_active = true;

        timer_start(TIMER_ADJUSTMENT, HOLD_MS);

        return;
    }

    if (timer_expired(TIMER_ADJUSTMENT))
    {
        adjust_color();

        timer_start(
            TIMER_ADJUSTMENT,
            UPDATE_MS);
    }
}

void color_picker_init(void)
{
    if (storage_load(&hue, &saturation, &brightness))
    {
        NRF_LOG_INFO("Saved color restored");
    }
    else
    {
        NRF_LOG_INFO("Using default color");
    }
    update_color();
    indicator_init();
    NRF_LOG_INFO("Initial HSV: H=%u S=%u V=%u",
             (uint32_t)hue,
             (uint32_t)saturation,
             (uint32_t)brightness);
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