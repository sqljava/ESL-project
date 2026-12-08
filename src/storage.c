#include <stdint.h>
#include "nrf.h"
#include "storage.h"

#define STORAGE_ADDRESS 0x7F000U
#define STORAGE_MAGIC   0x48535631U

typedef union
{
    float value;
    uint32_t word;
} float_word_t;

static bool hsv_valid(float h, float s, float v)
{
    return h >= 0.0f && h < 360.0f &&
           s >= 0.0f && s <= 100.0f &&
           v >= 0.0f && v <= 100.0f;
}

static void nvmc_wait(void)
{
    while (NRF_NVMC->READY == NVMC_READY_READY_Busy)
    {
    }
}

bool storage_load(float *h, float *s, float *v)
{
    const volatile uint32_t *flash =
        (const volatile uint32_t *)STORAGE_ADDRESS;

    if (flash[0] != STORAGE_MAGIC)
    {
        return false;
    }

    float_word_t hue = {.word = flash[1]};
    float_word_t saturation = {.word = flash[2]};
    float_word_t brightness = {.word = flash[3]};

    if (!hsv_valid(hue.value,
                   saturation.value,
                   brightness.value))
    {
        return false;
    }

    *h = hue.value;
    *s = saturation.value;
    *v = brightness.value;

    return true;
}

bool storage_save(float h, float s, float v)
{
    if (!hsv_valid(h, s, v))
    {
        return false;
    }

    float old_h, old_s, old_v;

    // Avoid unnecessary flash erase cycles.
    if (storage_load(&old_h, &old_s, &old_v))
    {
        if (h == old_h && s == old_s && v == old_v)
        {
            return true;
        }
    }

    float_word_t hue = {.value = h};
    float_word_t saturation = {.value = s};
    float_word_t brightness = {.value = v};

    volatile uint32_t *flash =
        (volatile uint32_t *)STORAGE_ADDRESS;

    nvmc_wait();

    // Enable page erasing.
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Een;
    nvmc_wait();

    NRF_NVMC->ERASEPAGE = STORAGE_ADDRESS;
    nvmc_wait();

    // Enable flash writing.
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen;
    nvmc_wait();

    flash[1] = hue.word;
    nvmc_wait();

    flash[2] = saturation.word;
    nvmc_wait();

    flash[3] = brightness.word;
    nvmc_wait();

    // Write validity marker last.
    flash[0] = STORAGE_MAGIC;
    nvmc_wait();

    // Return to read-only mode.
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren;
    nvmc_wait();

    return flash[0] == STORAGE_MAGIC &&
           flash[1] == hue.word &&
           flash[2] == saturation.word &&
           flash[3] == brightness.word;
}