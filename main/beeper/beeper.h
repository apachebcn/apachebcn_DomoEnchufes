/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-20
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Zumbador pasivo por PWM (LEDC): tono a frecuencia fija con corte por tiempo.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "driver/ledc.h"
#include "esp_timer.h"


struct BeeperConfig
{
    uint8_t pin;                        // GPIO del zumbador
    ledc_mode_t speedMode;
    ledc_timer_t timerNum;
    ledc_channel_t channel;
    ledc_timer_bit_t dutyResolution;
};


class BeeperClass
{
    private:
        BeeperConfig _config;
        esp_timer_handle_t _offTimer;
        SemaphoreHandle_t _mutex;
        uint32_t _duty;
        int64_t _offDeadlineUs;
        bool _ready;

        void _lock();
        void _unlock();
        void _writeDuty(uint32_t duty);
        static void _offCallback(void* arg);

    public:

        BeeperClass();

        void setup(const BeeperConfig& config);

        // Emite un tono y lo corta a los durationMs (no bloquea)
        void tone(uint16_t freqHz, uint16_t durationMs);

        void off();

        bool isReady() const { return _ready; }
};
