/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

static const char* LOG_TAG __attribute__((unused)) = "Relays595Class";

#include <cstdio>
#include <cstring>

#include "driver/gpio.h"
#include "esp_rom_sys.h"

#include "relays595.h"
#include "print_uart/print_uart.h"
#include "print_uart/custom/levels.h"
#include "./custom/relays595_define.h"


static const Relays595Output s_relayOutputs[RL595_RELAY_COUNT] =
{
    RL595_RELAY_OUTPUT_TABLE
};
static_assert(sizeof(s_relayOutputs) / sizeof(s_relayOutputs[0]) == RL595_RELAY_COUNT,
              "RL595_RELAY_OUTPUT_TABLE debe tener una entrada por relé");

Relays595Class Relays595;   // Objeto global


Relays595Class::Relays595Class()
    : _config(),
      _buffer(),
      _ready(false),
      _enabled(false),
      _inhibited(false),
      _lastLoggedWord(0xFFFF),
      _mutex(xSemaphoreCreateRecursiveMutex())
{
}


void Relays595Class::_lock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreTakeRecursive(_mutex, portMAX_DELAY);
    }
}


void Relays595Class::_unlock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreGiveRecursive(_mutex);
    }
}


void Relays595Class::setup()
{
    _config = relays595GetConfig();

    if (_config.chipCount == 0)
    {
        _config.chipCount = 1;
    }
    if (_config.chipCount > SHIFT595_MAX_CHIPS)
    {
        _config.chipCount = SHIFT595_MAX_CHIPS;
    }

    // LATCH, CLOCK, DATA y /OE son salidas
    gpio_config_t outConf = {};
    outConf.intr_type = GPIO_INTR_DISABLE;
    outConf.mode = GPIO_MODE_OUTPUT;
    outConf.pin_bit_mask = (1ULL << _config.pinLatch) |
                           (1ULL << _config.pinClock) |
                           (1ULL << _config.pinData) |
                           (1ULL << _config.pinEnable);
    outConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    outConf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&outConf);

    // Reposo: reloj y datos a 0, latch a 0, salidas deshabilitadas (/OE alto)
    gpio_set_level((gpio_num_t)_config.pinClock, 0);
    gpio_set_level((gpio_num_t)_config.pinData, 0);
    gpio_set_level((gpio_num_t)_config.pinLatch, 0);
    gpio_set_level((gpio_num_t)_config.pinEnable, 1);

    std::memset(_buffer, 0, sizeof(_buffer));
    _ready = true;
    _enabled = false;

    // Limpiar los registros y activar las salidas con todos los relés a 0
    write();
    setEnabled(true);

    printUartI(LOG_TAG_RELAYS, "relés 595: %d chip(s), %d salidas (LATCH=%d, CLOCK=%d, DATA=%d, OE=%d)",
               _config.chipCount, _config.chipCount * 8,
               _config.pinLatch, _config.pinClock, _config.pinData, _config.pinEnable);
}


void Relays595Class::clockPulse()
{
    gpio_set_level((gpio_num_t)_config.pinClock, 1);
    esp_rom_delay_us(SHIFT595_CLOCK_DELAY_US);
    gpio_set_level((gpio_num_t)_config.pinClock, 0);
    esp_rom_delay_us(SHIFT595_CLOCK_DELAY_US);
}


void Relays595Class::shiftOut(uint8_t value)
{
    // MSB primero: el primer bit que entra acaba en la salida QH de su chip
    for (int8_t i = 7; i >= 0; --i)
    {
        gpio_set_level((gpio_num_t)_config.pinData, (value >> i) & 0x01);
        clockPulse();
    }
}


void Relays595Class::latch()
{
    gpio_set_level((gpio_num_t)_config.pinLatch, 0);
    esp_rom_delay_us(SHIFT595_CLOCK_DELAY_US);
    gpio_set_level((gpio_num_t)_config.pinLatch, 1);
    esp_rom_delay_us(SHIFT595_CLOCK_DELAY_US);
}


void Relays595Class::write()
{
    if (!_ready)
    {
        return;
    }

    _lock();

    // El primer byte que se envía es el que queda en el chip más lejano de la
    // cadena, así que se empieza por el último chip.
    gpio_set_level((gpio_num_t)_config.pinLatch, 0);

    for (int8_t chip = (int8_t)_config.chipCount - 1; chip >= 0; --chip)
    {
        // Inhibido: al hardware le llegan ceros, pero _buffer conserva el estado
        shiftOut(_inhibited ? 0 : _buffer[chip]);
    }

    latch();

    // Traza de lo que se envía a la cadena: solo si el log de algún botón está en
    // DEBUG (tag RELAYS) y solo cuando cambia el valor (los reenvíos son idénticos).
    if (getWord() != _lastLoggedWord)
    {
        _lastLoggedWord = getWord();

        char chips[3 * SHIFT595_MAX_CHIPS + 1] = {};
        for (uint8_t chip = 0; chip < _config.chipCount; ++chip)
        {
            snprintf(chips + chip * 3, sizeof(chips) - chip * 3, "%02X ", _buffer[chip]);
        }
        printUartD(LOG_TAG_RELAYS, "word=0x%04X chips=[%s] OE=%d (0=activo)",
                   getWord(), chips, gpio_get_level((gpio_num_t)_config.pinEnable));
    }

    _unlock();
}


void Relays595Class::setBit(uint8_t chip, uint8_t bit, bool value)
{
    if (!_ready || chip >= _config.chipCount || bit > 7)
    {
        return;
    }

    _lock();

    if (value)
    {
        _buffer[chip] |= (uint8_t)(1u << bit);
    }
    else
    {
        _buffer[chip] &= (uint8_t)~(1u << bit);
    }

    write();

    _unlock();
}


void Relays595Class::setByte(uint8_t chip, uint8_t value)
{
    if (!_ready || chip >= _config.chipCount)
    {
        return;
    }

    _lock();

    _buffer[chip] = value;
    write();

    _unlock();
}


void Relays595Class::setRelay(uint8_t relay, bool value)
{
    if (relay < 1 || relay > RL595_RELAY_COUNT)
    {
        return;
    }

    const Relays595Output& out = s_relayOutputs[relay - 1];
    setBit(out.chip, out.bit, value);
}


void Relays595Class::setWord(uint16_t value)
{
    if (!_ready)
    {
        return;
    }

    _lock();

    std::memset(_buffer, 0, sizeof(_buffer));

    for (uint8_t relay = 1; relay <= RL595_RELAY_COUNT; ++relay)
    {
        if (((value >> (relay - 1)) & 0x01) == 0)
        {
            continue;
        }

        const Relays595Output& out = s_relayOutputs[relay - 1];
        if (out.chip < _config.chipCount)
        {
            _buffer[out.chip] |= (uint8_t)(1u << out.bit);
        }
    }

    write();

    _unlock();
}


uint16_t Relays595Class::getWord() const
{
    uint16_t value = 0;

    if (!_ready)
    {
        return value;
    }

    for (uint8_t relay = 1; relay <= RL595_RELAY_COUNT; ++relay)
    {
        const Relays595Output& out = s_relayOutputs[relay - 1];
        if (out.chip < _config.chipCount && ((_buffer[out.chip] >> out.bit) & 0x01) != 0)
        {
            value |= (uint16_t)(1u << (relay - 1));
        }
    }

    return value;
}


uint8_t Relays595Class::getRelayForOutput(uint8_t chip, uint8_t bit)
{
    for (uint8_t relay = 1; relay <= RL595_RELAY_COUNT; ++relay)
    {
        if (s_relayOutputs[relay - 1].chip == chip && s_relayOutputs[relay - 1].bit == bit)
        {
            return relay;
        }
    }

    return 0;
}


void Relays595Class::allOff()
{
    if (!_ready)
    {
        return;
    }

    _lock();

    std::memset(_buffer, 0, sizeof(_buffer));
    write();

    _unlock();
}


void Relays595Class::setInhibited(bool inhibited)
{
    if (!_ready || _inhibited == inhibited)
    {
        return;
    }

    _inhibited = inhibited;
    write();

    printUartI(LOG_TAG_RELAYS, "relés %s (CFG_INHIBITE_RELAYS)",
               inhibited ? "inhibidos: no conmutan" : "activos");
}


void Relays595Class::setEnabled(bool enabled)
{
    if (!_ready)
    {
        return;
    }

    _lock();

    _enabled = enabled;
    gpio_set_level((gpio_num_t)_config.pinEnable, enabled ? 0 : 1);   // /OE activo a nivel bajo

    printUartD(LOG_TAG_RELAYS, "OE=%d (GPIO%d = %d)", enabled ? 1 : 0, _config.pinEnable,
               gpio_get_level((gpio_num_t)_config.pinEnable));

    _unlock();
}


bool Relays595Class::getBit(uint8_t chip, uint8_t bit) const
{
    if (!_ready || chip >= _config.chipCount || bit > 7)
    {
        return false;
    }

    return ((_buffer[chip] >> bit) & 0x01) != 0;
}


uint8_t Relays595Class::getByte(uint8_t chip) const
{
    if (!_ready || chip >= _config.chipCount)
    {
        return 0;
    }

    return _buffer[chip];
}
