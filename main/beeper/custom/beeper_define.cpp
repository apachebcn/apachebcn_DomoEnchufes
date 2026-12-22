/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-20
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "./beeper_define.h"


static BeeperClass s_beeper;

static esp_timer_handle_t s_doubleBeepTimer = nullptr;
static uint16_t s_doubleBeepFreq = BEEP_FREQ_HZ;
static uint16_t s_doubleBeepDurationMs = BEEP_BUTTON_MS;

static const BeeperConfig s_config =
{
    BEEP_PIN,
    LEDC_LOW_SPEED_MODE,
    LEDC_TIMER_0,
    LEDC_CHANNEL_0,
    LEDC_TIMER_10_BIT
};


static void doubleBeepSecondTone(void* arg)
{
    (void)arg;
    s_beeper.tone(s_doubleBeepFreq, s_doubleBeepDurationMs);
}


const BeeperConfig& beeperGetConfig()
{
    return s_config;
}


BeeperClass& beeper()
{
    return s_beeper;
}


void beeperSetup()
{
    s_beeper.setup(beeperGetConfig());
}


void beeperBeep(uint16_t freqHz, uint16_t durationMs)
{
    s_beeper.tone(freqHz, durationMs);
}


void beeperDoubleBeep(uint16_t freqHz, uint16_t durationMs)
{
    if (freqHz == 0 || durationMs == 0)
    {
        return;
    }

    s_doubleBeepFreq = freqHz;
    s_doubleBeepDurationMs = durationMs;

    s_beeper.tone(freqHz, durationMs);

    if (s_doubleBeepTimer == nullptr)
    {
        esp_timer_create_args_t args = {};
        args.callback = &doubleBeepSecondTone;
        args.arg = nullptr;
        args.dispatch_method = ESP_TIMER_TASK;
        args.name = "beeper_double";

        if (esp_timer_create(&args, &s_doubleBeepTimer) != ESP_OK)
        {
            return;
        }
    }

    esp_timer_stop(s_doubleBeepTimer);
    esp_timer_start_once(s_doubleBeepTimer, (uint64_t)(durationMs + BEEP_DOUBLE_GAP_MS) * 1000);
}


void beeperStartupEffect()
{
    for (uint8_t i = 0; i < BEEP_BOOT_BEEPS; ++i)
    {
        s_beeper.tone(BEEP_FREQ_HZ, BEEP_BOOT_MS);
        vTaskDelay(pdMS_TO_TICKS(BEEP_BOOT_MS + BEEP_BOOT_GAP_MS));
    }
}
