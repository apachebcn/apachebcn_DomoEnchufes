/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

static const char* LOG_TAG __attribute__((unused)) = "StatusLedsClass";

#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "print_uart/print_uart.h"

#include "status_leds.h"


StatusLedsClass::StatusLedsClass()
    : _config(),
      _ready(false)
{
}


void StatusLedsClass::setup(const StatusLedsConfig& config)
{
    _config = config;

    // Los tres LEDs son salidas (GPIO alto = LED encendido). Se configuran como
    // entrada+salida para poder leer el nivel real del pad con gpio_get_level()
    // (con GPIO_MODE_OUTPUT el buffer de entrada queda desactivado y se lee 0).
    gpio_config_t outConf = {};
    outConf.intr_type = GPIO_INTR_DISABLE;
    outConf.mode = GPIO_MODE_INPUT_OUTPUT;
    outConf.pin_bit_mask = (1ULL << _config.pinPower) |
                           (1ULL << _config.pinWifi) |
                           (1ULL << _config.pinOta);
    outConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    outConf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&outConf);

    // Alimentación siempre encendida; los testigos arrancan apagados
    gpio_set_level((gpio_num_t)_config.pinPower, 1);
    gpio_set_level((gpio_num_t)_config.pinWifi, 0);
    gpio_set_level((gpio_num_t)_config.pinOta, 0);

    _ready = true;

    printUart("✅ LEDs de estado: POWER(GPIO%d) fijo, WIFI(GPIO%d), OTA(GPIO%d)\n\r",
              _config.pinPower, _config.pinWifi, _config.pinOta);
}


void StatusLedsClass::_write(uint8_t pin, bool on)
{
    if (!_ready)
    {
        return;
    }

    gpio_set_level((gpio_num_t)pin, on ? 1 : 0);
}


void StatusLedsClass::setWifi(bool on)
{
    _write(_config.pinWifi, on);
}


void StatusLedsClass::setDownloading(bool on)
{
    _write(_config.pinOta, on);
    _write(_config.pinWifi, on);
}


void StatusLedsClass::testOn()
{
    if (!_ready)
    {
        printUart("❌ TEST LEDS: LEDs de estado de la placa principal no listos\n\r");
        return;
    }

    printUart("TEST LEDS -> principal todos ON\n\r");

    _write(_config.pinPower, true);
    _write(_config.pinWifi, true);
    _write(_config.pinOta, true);
}


void StatusLedsClass::testOff()
{
    if (!_ready)
    {
        return;
    }

    _write(_config.pinPower, false);
    _write(_config.pinWifi, false);
    _write(_config.pinOta, false);
    printUart("TEST LEDS -> principal todos OFF\n\r");
}


void StatusLedsClass::test(uint16_t durationMs)
{
    testOn();

    if (!_ready)
    {
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(durationMs));
    testOff();
}
