#include <stdbool.h>
#include <stdint.h>

#include "cli.h"
#include "app_usbd.h"
#include "app_usbd_cdc_acm.h"
#include "app_error.h"
#include "nrfx_usbd.h"
#include "nrf_log.h"

static void cli_event_handler(
    app_usbd_class_inst_t const *p_inst,
    app_usbd_cdc_acm_user_event_t event);

APP_USBD_CDC_ACM_GLOBAL_DEF(
    m_cli,
    cli_event_handler,
    2,
    3,
    NRFX_USBD_EPIN(4),
    NRFX_USBD_EPIN(3),
    NRFX_USBD_EPOUT(3),
    APP_USBD_CDC_COMM_PROTOCOL_AT_V250
);

static uint8_t rx_byte;
static uint8_t tx_byte;

static bool port_open;
static bool rx_pending;
static bool rx_ready;
static bool tx_busy;

static void cli_event_handler(
    app_usbd_class_inst_t const *p_inst,
    app_usbd_cdc_acm_user_event_t event)
{
    (void)p_inst;

    switch (event)
    {
        case APP_USBD_CDC_ACM_USER_EVT_PORT_OPEN:
            NRF_LOG_INFO("CLI port opened");
            port_open = true;
            rx_pending = false;
            rx_ready = false;
            tx_busy = false;
            break;

        case APP_USBD_CDC_ACM_USER_EVT_PORT_CLOSE:
            port_open = false;
            rx_pending = false;
            rx_ready = false;
            tx_busy = false;
            break;

        case APP_USBD_CDC_ACM_USER_EVT_RX_DONE:
            rx_pending = false;
            rx_ready = true;
            break;

        case APP_USBD_CDC_ACM_USER_EVT_TX_DONE:
            tx_busy = false;
            break;

        default:
            break;
    }
}

void cli_init(void)
{
    app_usbd_class_inst_t const *p_class =
        app_usbd_cdc_acm_class_inst_get(&m_cli);

    APP_ERROR_CHECK(app_usbd_class_append(p_class));
}

bool cli_process(void)
{
    if (!port_open || tx_busy)
    {
        return false;
    }

    if (!rx_ready && !rx_pending)
    {
        ret_code_t ret =
            app_usbd_cdc_acm_read(
                &m_cli, &rx_byte, 1);

        if (ret == NRF_SUCCESS)
        {
            rx_ready = true;
        }
        else if (ret == NRF_ERROR_IO_PENDING)
        {
            rx_pending = true;
        }
        else
        {
            return false;
        }
    }

    if (rx_ready)
    {
        tx_byte = rx_byte;

        ret_code_t ret =
            app_usbd_cdc_acm_write(
                &m_cli, &tx_byte, 1);

        if (ret == NRF_SUCCESS)
        {
            tx_busy = true;
            rx_ready = false;
            return true;
        }
    }

    return false;
}