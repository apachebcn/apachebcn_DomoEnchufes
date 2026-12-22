/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-15
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

static const char* LOG_TAG __attribute__((unused)) = "ShiftLedsClass";

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "print_uart/print_uart.h"
#include "print_uart/custom/levels.h"

#include "shiftleds.h"


ShiftLedsClass::ShiftLedsClass()
    : _bus(nullptr),
      _chain(0),
      _count(0),
      _ledBits(),
      _usedMask(0),
      _word(0),
      _applied(0),
      _overrideActive(false),
      _overrideMask(0),
      _ready(false)
{
}


uint8_t ShiftLedsClass::_bitOf(uint8_t led) const
{
    return (led >= 1 && led <= 16) ? _ledBits[led - 1] : 0;
}


void ShiftLedsClass::setup(ShiftBusClass& bus, uint8_t chain, uint8_t count, const uint8_t* ledBits)
{
    _bus = &bus;
    _chain = chain;
    _count = (count > 16) ? 16 : count;
    _word = 0;
    _applied = 0xFFFF;      // Fuerza el primer envío aunque el valor sea 0
    _overrideActive = false;
    _overrideMask = 0;
    _usedMask = 0;

    // Mapa LED lógico -> bit de la cadena. Los bits fuera de rango se ignoran
    // (el LED se queda en su bit natural) para no romper si el mapa está mal.
    for (uint8_t led = 1; led <= _count; ++led)
    {
        const uint8_t natural = (uint8_t)(led - 1);
        const uint8_t mapped = (ledBits != nullptr) ? ledBits[led - 1] : natural;

        _ledBits[led - 1] = (mapped < 16) ? mapped : natural;
        _usedMask |= (uint16_t)(1u << _ledBits[led - 1]);
    }

    _ready = bus.isReady() && (_count > 0) && (chain < bus.getChainCount595());

    _write();

    if (_ready)
    {
        printUartI(LOG_TAG_BUTTONS, "LEDs del bus: %d LED(s) en la cadena %d", _count, _chain);
    }
}


void ShiftLedsClass::_write()
{
    if (!_ready || _bus == nullptr)
    {
        return;
    }

    const uint16_t visible = (_overrideActive ? _overrideMask : _word) & _usedMask;

    if (visible == _applied)
    {
        return;
    }

    _applied = visible;
    _bus->setOutputWord(_chain, visible);
}


void ShiftLedsClass::set(uint8_t led, bool on)
{
    if (!_ready || led == 0 || led > _count)
    {
        return;
    }

    const uint16_t mask = (uint16_t)(1u << _bitOf(led));

    if (on)
    {
        _word |= mask;
    }
    else
    {
        _word &= (uint16_t)~mask;
    }

    _write();
}


bool ShiftLedsClass::get(uint8_t led) const
{
    if (!_ready || led == 0 || led > _count)
    {
        return false;
    }

    return ((_word >> _bitOf(led)) & 0x01) != 0;
}


void ShiftLedsClass::setAll(bool on)
{
    if (!_ready)
    {
        return;
    }

    _word = on ? _usedMask : 0;
    _write();
}


void ShiftLedsClass::setWord(uint16_t mask)
{
    if (!_ready)
    {
        return;
    }

    _word = (uint16_t)(mask & _usedMask);
    _write();
}


void ShiftLedsClass::setOverride(bool on)
{
    if (!_ready)
    {
        return;
    }

    _overrideActive = true;
    _overrideMask = on ? _usedMask : 0;
    _write();
}


void ShiftLedsClass::clearOverride()
{
    if (!_ready)
    {
        return;
    }

    _overrideActive = false;
    _write();
}


void ShiftLedsClass::testOn()
{
    if (!_ready)
    {
        printUart("❌ TEST LEDS: LEDs de la placa interface no listos "
                  "(CFG_INTERFACE_ENABLE = 0 o bus del panel sin configurar)\n\r");
        return;
    }

    printUart("TEST LEDS -> interface todos ON\n\r");

    _overrideActive = true;
    _overrideMask = _usedMask;
    _write();
}


void ShiftLedsClass::testOff()
{
    if (!_ready)
    {
        return;
    }

    _overrideMask = 0;
    _write();
    _overrideActive = false;
    _write();
    printUart("TEST LEDS -> interface todos OFF\n\r");
}


void ShiftLedsClass::test(uint16_t durationMs)
{
    testOn();

    if (!_ready)
    {
        return;
    }

    vTaskDelay(pdMS_TO_TICKS(durationMs));
    testOff();
}
