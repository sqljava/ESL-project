#include "usb.h"
#include "app_usbd.h"
#include "app_usbd_core.h"
#include "app_usbd_serial_num.h"
#include "app_error.h"
#include "nrfx_usbd.h"

static void usb_event_handler(app_usbd_event_type_t event)
{
    switch (event)
    {
        case APP_USBD_EVT_STOPPED:
            app_usbd_disable();
            break;

        case APP_USBD_EVT_POWER_DETECTED:
            if (!nrfx_usbd_is_enabled())
            {
                app_usbd_enable();
            }
            break;

        case APP_USBD_EVT_POWER_REMOVED:
            app_usbd_stop();
            break;

        case APP_USBD_EVT_POWER_READY:
            if (!nrfx_usbd_is_started())
            {
                app_usbd_start();
            }
            break;

        default:
            break;
    }
}

void usb_init(void)
{
    static const app_usbd_config_t config =
    {
        .ev_state_proc = usb_event_handler
    };

    app_usbd_serial_num_generate();

    APP_ERROR_CHECK(app_usbd_init(&config));
}

void usb_start(void)
{
    APP_ERROR_CHECK(app_usbd_power_events_enable());
}

void usb_process(void)
{
    while (app_usbd_event_queue_process())
    {
    }
}