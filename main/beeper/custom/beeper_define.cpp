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

static const BeeperConfig s_config =
{
    BEEP_PIN,
    LEDC_LOW_SPEED_MODE,
    LEDC_TIMER_0,
    LEDC_CHANNEL_0,
    LEDC_TIMER_10_BIT
};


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


void beeperStartupEffect()
{
    for (uint8_t i = 0; i < BEEP_BOOT_BEEPS; ++i)
    {
        s_beeper.tone(BEEP_FREQ_HZ, BEEP_BOOT_MS);
        vTaskDelay(pdMS_TO_TICKS(BEEP_BOOT_MS + BEEP_BOOT_GAP_MS));
    }
}
