#include "timer.h"
#include "nrf.h"

#define RTC_MASK 0xFFFFFFU
#define RTC_FREQUENCY 32768U

static volatile uint32_t expired_events = 0;

void timers_init(void)
{
    if (!(NRF_CLOCK->LFCLKSTAT &
          CLOCK_LFCLKSTAT_STATE_Msk))
    {
        NRF_CLOCK->LFCLKSRC =
            CLOCK_LFCLKSRC_SRC_RC;

        NRF_CLOCK->EVENTS_LFCLKSTARTED = 0;
        NRF_CLOCK->TASKS_LFCLKSTART = 1;

        while (!(NRF_CLOCK->LFCLKSTAT &
                 CLOCK_LFCLKSTAT_STATE_Msk))
        {
        }
    }

    NRF_RTC1->TASKS_STOP = 1;
    NRF_RTC1->INTENCLR = 0xFFFFFFFFU;
    NRF_RTC1->TASKS_CLEAR = 1;
    NRF_RTC1->PRESCALER = 0;

    for (uint32_t i = 0; i < 4; ++i)
    {
        NRF_RTC1->EVENTS_COMPARE[i] = 0;
    }

    NVIC_ClearPendingIRQ(RTC1_IRQn);
    NVIC_SetPriority(RTC1_IRQn, 6);
    NVIC_EnableIRQ(RTC1_IRQn);

    NRF_RTC1->TASKS_START = 1;
}

void timer_start(timer_channel_t channel,
                 uint32_t milliseconds)
{
    uint32_t ticks = (uint32_t)(
        ((uint64_t)milliseconds * RTC_FREQUENCY
         + 999U) / 1000U);

    if (ticks < 3U)
    {
        ticks = 3U;
    }

    uint32_t mask =
        RTC_INTENSET_COMPARE0_Msk << channel;

    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    NRF_RTC1->INTENCLR = mask;

    expired_events &= ~(1UL << channel);

    NRF_RTC1->CC[channel] =
        (NRF_RTC1->COUNTER + ticks) & RTC_MASK;

    NRF_RTC1->EVENTS_COMPARE[channel] = 0;
    NRF_RTC1->INTENSET = mask;

    __set_PRIMASK(primask);
}

void timer_stop(timer_channel_t channel)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    NRF_RTC1->INTENCLR =
        RTC_INTENSET_COMPARE0_Msk << channel;

    NRF_RTC1->EVENTS_COMPARE[channel] = 0;

    expired_events &= ~(1UL << channel);

    __set_PRIMASK(primask);
}

bool timer_expired(timer_channel_t channel)
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();

    uint32_t mask = 1UL << channel;

    bool expired = (expired_events & mask) != 0;

    expired_events &= ~mask;

    __set_PRIMASK(primask);

    return expired;
}

void RTC1_IRQHandler(void)
{
    for (uint32_t i = 0; i < 4; ++i)
    {
        uint32_t mask =
            RTC_INTENSET_COMPARE0_Msk << i;

        if ((NRF_RTC1->INTENSET & mask) &&
            NRF_RTC1->EVENTS_COMPARE[i])
        {
            NRF_RTC1->INTENCLR = mask;
            NRF_RTC1->EVENTS_COMPARE[i] = 0;

            expired_events |= 1UL << i;
        }
    }

    __DSB();
}

bool timers_pending(void)
{
    return expired_events != 0;
}