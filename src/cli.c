
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

#include "cli.h"
#include "app_usbd.h"
#include "app_usbd_cdc_acm.h"
#include "app_error.h"
#include "nrfx_usbd.h"
#include "color_picker.h"
#include "nrf_log.h"

#define LINE_SIZE 64
#define TX_SIZE 256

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

static char line[LINE_SIZE];
static size_t line_length;

static char tx_buffer[TX_SIZE];
static size_t tx_length;

static bool port_open;
static bool rx_pending;
static bool rx_ready;
static bool tx_busy;
static bool line_overflow;
static bool previous_cr;

static void cli_event_handler(
    app_usbd_class_inst_t const *p_inst,
    app_usbd_cdc_acm_user_event_t event)
{
    (void)p_inst;

    switch (event)
    {
        case APP_USBD_CDC_ACM_USER_EVT_PORT_OPEN:
            port_open = true;
            rx_pending = false;
            rx_ready = false;
            tx_busy = false;
            line_length = 0;
            tx_length = 0;
            line_overflow = false;
            previous_cr = false;

            NRF_LOG_INFO("CLI port opened");
            break;

        case APP_USBD_CDC_ACM_USER_EVT_PORT_CLOSE:
            port_open = false;
            rx_pending = false;
            rx_ready = false;
            tx_busy = false;
            tx_length = 0;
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

static void reply(const char *text)
{
    tx_length = strlen(text);

    if (tx_length >= sizeof(tx_buffer))
    {
        tx_length = sizeof(tx_buffer) - 1;
    }

    memcpy(tx_buffer, text, tx_length);
}

static void unknown_command(void)
{
    reply("\r\nUnknown command\r\n");
}

static void color_response(rgb_color_t rgb)
{
    int length = snprintf(
        tx_buffer,
        sizeof(tx_buffer),
        "\r\nColor set to R=%u G=%u B=%u\r\n",
        (unsigned int)rgb.r,
        (unsigned int)rgb.g,
        (unsigned int)rgb.b);

    if (length > 0 &&
        (size_t)length < sizeof(tx_buffer))
    {
        tx_length = (size_t)length;
    }
}

static bool parse_number(const char *text, float *value)
{
    if (text == NULL)
    {
        return false;
    }

    char *end;

    *value = strtof(text, &end);

    return end != text &&
           *end == '\0' &&
           isfinite(*value);
}

static void execute_command(void)
{
    line[line_length] = '\0';

    char *command = strtok(line, " \t");

    if (command == NULL)
    {
        reply("\r\n");
        return;
    }

    if (strcmp(command, "help") == 0)
    {
        if (strtok(NULL, " \t") != NULL)
        {
            unknown_command();
            return;
        }

        reply(
            "\r\nSupported commands:\r\n"
            "RGB <red> <green> <blue>\r\n"
            "    RGB range: 0-255\r\n"
            "HSV <hue> <saturation> <value>\r\n"
            "    H: 0-360, S/V: 0-100\r\n"
            "help - show commands\r\n");

        return;
    }

    if (strcmp(command, "RGB") != 0 &&
        strcmp(command, "HSV") != 0)
    {
        unknown_command();
        return;
    }

    float a, b, c;

    if (!parse_number(strtok(NULL, " \t"), &a) ||
        !parse_number(strtok(NULL, " \t"), &b) ||
        !parse_number(strtok(NULL, " \t"), &c) ||
        strtok(NULL, " \t") != NULL)
    {
        unknown_command();
        return;
    }

    if (strcmp(command, "RGB") == 0)
    {
        if (a < 0 || a > 255 ||
            b < 0 || b > 255 ||
            c < 0 || c > 255 ||
            floorf(a) != a ||
            floorf(b) != b ||
            floorf(c) != c)
        {
            unknown_command();
            return;
        }

        rgb_color_t rgb = {
            .r = (uint8_t)a,
            .g = (uint8_t)b,
            .b = (uint8_t)c
        };

        color_picker_set_rgb(rgb);
        color_response(rgb);
    }
    else
    {
        if (a < 0 || a > 360 ||
            b < 0 || b > 100 ||
            c < 0 || c > 100)
        {
            unknown_command();
            return;
        }

        rgb_color_t rgb =
            color_picker_set_hsv(a, b, c);

        color_response(rgb);
    }
}

static void process_character(uint8_t ch)
{
    if (ch == '\n' && previous_cr)
    {
        previous_cr = false;
        return;
    }

    previous_cr = (ch == '\r');

    if (ch == '\r' || ch == '\n')
    {
        if (line_overflow)
        {
            unknown_command();
        }
        else
        {
            execute_command();
        }

        line_length = 0;
        line_overflow = false;
        return;
    }

    if (ch == 8 || ch == 127)
    {
        if (line_length > 0 && !line_overflow)
        {
            line_length--;
            reply("\b \b");
        }

        return;
    }

    if ((ch >= 32 && ch <= 126) || ch == '\t')
    {
        if (line_length < LINE_SIZE - 1 &&
            !line_overflow)
        {
            line[line_length++] = (char)ch;

            tx_buffer[0] = (char)ch;
            tx_length = 1;
        }
        else
        {
            line_overflow = true;
        }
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

    if (tx_length > 0)
    {
        ret_code_t ret =
            app_usbd_cdc_acm_write(
                &m_cli, tx_buffer, tx_length);

        if (ret == NRF_SUCCESS)
        {
            tx_busy = true;
            tx_length = 0;
            return true;
        }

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
        rx_ready = false;

        process_character(rx_byte);

        return true;
    }

    return false;
}
