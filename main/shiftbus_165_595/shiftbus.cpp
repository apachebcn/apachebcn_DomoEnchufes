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

static const char* LOG_TAG __attribute__((unused)) = "ShiftBusClass";

#include <cstdio>
#include <cstring>

#include "driver/gpio.h"
#include "esp_rom_sys.h"

#include "shiftbus.h"
#include "print_uart/print_uart.h"
#include "print_uart/custom/levels.h"


ShiftBusClass::ShiftBusClass()
    : _config(),
      _inBuffer(),
      _outBuffer(),
      _enabled(),
      _outBits(0),
      _ready(false),
      _lastLoggedWord{0xFFFF, 0xFFFF},
      _buttonsList(),
      _mutex(xSemaphoreCreateRecursiveMutex())
{
}


void ShiftBusClass::_lock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreTakeRecursive(_mutex, portMAX_DELAY);
    }
}


void ShiftBusClass::_unlock()
{
    if (_mutex != nullptr)
    {
        xSemaphoreGiveRecursive(_mutex);
    }
}


void ShiftBusClass::configurePins()
{
    uint64_t outputs = (1ULL << _config.pinLoad) | (1ULL << _config.pinClock);

    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        outputs |= (1ULL << _config.chain595[chain].pinData);
        if (_config.chain595[chain].pinEnable != SHIFTBUS_NO_ENABLE)
        {
            outputs |= (1ULL << _config.chain595[chain].pinEnable);
        }
    }

    gpio_config_t outConf = {};
    outConf.intr_type = GPIO_INTR_DISABLE;
    outConf.mode = GPIO_MODE_OUTPUT;
    outConf.pin_bit_mask = outputs;
    outConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
    outConf.pull_up_en = GPIO_PULLUP_DISABLE;
    gpio_config(&outConf);

    // El Q7 del último 165 es la única entrada del bus
    if (_config.chipCount165 > 0)
    {
        gpio_config_t inConf = {};
        inConf.intr_type = GPIO_INTR_DISABLE;
        inConf.mode = GPIO_MODE_INPUT;
        inConf.pin_bit_mask = (1ULL << _config.pinData165);
        inConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        inConf.pull_up_en = GPIO_PULLUP_DISABLE;
        gpio_config(&inConf);
    }
}


void ShiftBusClass::setup(const ShiftBusConfig& config)
{
    _config = config;

    if (_config.chipCount165 > SHIFTBUS_MAX_CHIPS)
    {
        _config.chipCount165 = SHIFTBUS_MAX_CHIPS;
    }
    if (_config.chainCount595 > SHIFTBUS_MAX_CHAINS)
    {
        _config.chainCount595 = SHIFTBUS_MAX_CHAINS;
    }

    _outBits = 0;
    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        if (_config.chain595[chain].chipCount == 0)
        {
            _config.chain595[chain].chipCount = 1;
        }
        if (_config.chain595[chain].chipCount > SHIFTBUS_MAX_CHIPS)
        {
            _config.chain595[chain].chipCount = SHIFTBUS_MAX_CHIPS;
        }

        const uint8_t bits = _config.chain595[chain].chipCount * 8;
        if (bits > _outBits)
        {
            _outBits = bits;
        }
    }

    configurePins();

    // Reposo: reloj y datos a 0, latch inactivo y salidas deshabilitadas
    gpio_set_level((gpio_num_t)_config.pinClock, 0);
    gpio_set_level((gpio_num_t)_config.pinLoad, 1);
    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        gpio_set_level((gpio_num_t)_config.chain595[chain].pinData, 0);
        if (_config.chain595[chain].pinEnable != SHIFTBUS_NO_ENABLE)
        {
            gpio_set_level((gpio_num_t)_config.chain595[chain].pinEnable, 1);
        }
        _enabled[chain] = false;
    }

    std::memset(_inBuffer, 0, sizeof(_inBuffer));
    std::memset(_outBuffer, 0, sizeof(_outBuffer));
    _ready = true;

    // Limpiar los registros y habilitar las salidas con todo a 0
    writeOutputs();
    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        setEnabled(chain, true);
    }

    printUartI(LOG_TAG_BUTTONS, "bus panel listo: 165=%d chip(s), 595=%d cadena(s) (LOAD=%d, CLOCK=%d)",
               _config.chipCount165, _config.chainCount595, _config.pinLoad, _config.pinClock);
}


void ShiftBusClass::stop()
{
    _lock();

    // Si nunca se configuró (p.ej. arranque con la placa interface desactivada)
    // no hay pines que liberar: _config está a 0 y tocarlos sería un error
    // (GPIO0 es pin de arranque).
    if (!_ready)
    {
        _unlock();
        return;
    }

    uint64_t pins = (1ULL << _config.pinLoad) | (1ULL << _config.pinClock);

    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        pins |= (1ULL << _config.chain595[chain].pinData);
        if (_config.chain595[chain].pinEnable != SHIFTBUS_NO_ENABLE)
        {
            pins |= (1ULL << _config.chain595[chain].pinEnable);
        }
    }
    if (_config.chipCount165 > 0)
    {
        pins |= (1ULL << _config.pinData165);
    }

    // Antes de soltar los pines: dejar el bus en reposo y las salidas 595
    // deshabilitadas (/OE alto), para que las cadenas no queden con un estado
    // indefinido al pasar las patas a alta impedancia.
    gpio_set_level((gpio_num_t)_config.pinClock, 0);
    gpio_set_level((gpio_num_t)_config.pinLoad, 1);
    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        gpio_set_level((gpio_num_t)_config.chain595[chain].pinData, 0);
        if (_config.chain595[chain].pinEnable != SHIFTBUS_NO_ENABLE)
        {
            gpio_set_level((gpio_num_t)_config.chain595[chain].pinEnable, 1);
        }
    }

    // Alta impedancia: no se conduce nada y el pull-down externo mantiene el
    // dato a 0 (ningún botón pulsado).
    if (pins != 0)
    {
        gpio_config_t inConf = {};
        inConf.intr_type = GPIO_INTR_DISABLE;
        inConf.mode = GPIO_MODE_INPUT;
        inConf.pin_bit_mask = pins;
        inConf.pull_down_en = GPIO_PULLDOWN_DISABLE;
        inConf.pull_up_en = GPIO_PULLUP_DISABLE;
        gpio_config(&inConf);
    }

    _config = ShiftBusConfig{};
    _outBits = 0;
    _ready = false;
    std::memset(_inBuffer, 0, sizeof(_inBuffer));
    std::memset(_outBuffer, 0, sizeof(_outBuffer));
    for (uint8_t chain = 0; chain < SHIFTBUS_MAX_CHAINS; ++chain)
    {
        _enabled[chain] = false;
    }

    _unlock();

    printUartI(LOG_TAG_BUTTONS, "bus panel detenido: pines liberados");
}


void ShiftBusClass::clearButtons()
{
    for (ShiftButtonClass* button : _buttonsList)
    {
        delete button;
    }
    _buttonsList.clear();
}


void ShiftBusClass::clockPulse()
{
    gpio_set_level((gpio_num_t)_config.pinClock, 1);
    esp_rom_delay_us(SHIFTBUS_CLOCK_DELAY_US);
    gpio_set_level((gpio_num_t)_config.pinClock, 0);
    esp_rom_delay_us(SHIFTBUS_CLOCK_DELAY_US);
}


void ShiftBusClass::latchPulse()
{
    gpio_set_level((gpio_num_t)_config.pinLoad, 0);
    esp_rom_delay_us(SHIFTBUS_CLOCK_DELAY_US);
    gpio_set_level((gpio_num_t)_config.pinLoad, 1);
    esp_rom_delay_us(SHIFTBUS_CLOCK_DELAY_US);
}


void ShiftBusClass::readInputs()
{
    if (!_ready)
    {
        return;
    }

    _lock();

    if (_config.chipCount165 > 0)
    {
        // Carga paralela: SH/LD a nivel bajo y vuelta a alto
        latchPulse();

        std::memset(_inBuffer, 0, sizeof(_inBuffer));

        const uint16_t totalBits = (uint16_t)_config.chipCount165 * 8;

        for (uint16_t i = 0; i < totalBits; ++i)
        {
            // El primer bit que sale es la entrada H del último chip de la cadena
            const uint8_t chip = _config.chipCount165 - 1 - (i / 8);
            const uint8_t bit = 7 - (i % 8);

            if (gpio_get_level((gpio_num_t)_config.pinData165))
            {
                _inBuffer[chip] |= (uint8_t)(1u << bit);
            }

            clockPulse();
        }

        if (_config.activeLow165)
        {
            for (uint8_t chip = 0; chip < _config.chipCount165; ++chip)
            {
                _inBuffer[chip] = (uint8_t)~_inBuffer[chip];
            }
        }

        for (auto& button : _buttonsList)
        {
            button->update(getInput(button->getChipNum(), button->getBitNum()));
        }
    }

    // Los relojes de la lectura han desplazado los 595: se reenvían sus salidas
    writeOutputs();

    _unlock();
}


void ShiftBusClass::writeOutputs()
{
    if (!_ready || _config.chainCount595 == 0)
    {
        return;
    }

    _lock();

    // El primer byte que se envía es el que queda en el chip más lejano de cada
    // cadena, así que se recorre de bit más alto al más bajo.
    gpio_set_level((gpio_num_t)_config.pinLoad, 0);

    for (int16_t i = (int16_t)_outBits - 1; i >= 0; --i)
    {
        for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
        {
            const uint8_t chainBits = _config.chain595[chain].chipCount * 8;
            uint8_t level = 0;

            if (i < chainBits)
            {
                level = (uint8_t)((_outBuffer[chain][i / 8] >> (i % 8)) & 0x01);
            }

            gpio_set_level((gpio_num_t)_config.chain595[chain].pinData, level);
        }

        clockPulse();
    }

    gpio_set_level((gpio_num_t)_config.pinLoad, 1);
    esp_rom_delay_us(SHIFTBUS_CLOCK_DELAY_US);

    // Traza de salidas: solo si el log de algún botón está en DEBUG (tag SHIFTBUS)
    // y solo cuando cambia el valor (readInputs reescribe el bus a 10 Hz).
    for (uint8_t chain = 0; chain < _config.chainCount595; ++chain)
    {
        const uint16_t word = getOutputWord(chain);

        if (word != _lastLoggedWord[chain])
        {
            _lastLoggedWord[chain] = word;
            printUartD(LOG_TAG_BUTTONS, "cadena %d word=0x%04X OE=%d", chain, word, isEnabled(chain) ? 1 : 0);
        }
    }

    _unlock();
}


ShiftButtonClass* ShiftBusClass::addButton(uint8_t chip, uint8_t bit, const std::string& name, uint8_t longPressSeconds)
{
    ShiftButtonClass* button = new ShiftButtonClass(chip, bit, name, longPressSeconds);

    _buttonsList.push_back(button);

    // Tag de log por posición (BTN1, BTN2...): print_uart lo resuelve a CFG_LOG_LEVEL_BTN<n>
    button->setLogTag("BTN" + std::to_string(_buttonsList.size()));

    printUartD(LOG_TAG_BUTTONS, "botón %s: chip 165 %d, bit %d", name.c_str(), chip, bit);

    return button;
}


ShiftButtonClass* ShiftBusClass::getButton(size_t index) const
{
    if (index >= _buttonsList.size())
    {
        return nullptr;
    }
    return _buttonsList[index];
}


ShiftButtonClass* ShiftBusClass::getButtonByName(const std::string& name) const
{
    for (auto& button : _buttonsList)
    {
        if (button->getName() == name)
        {
            return button;
        }
    }
    return nullptr;
}


std::vector<ShiftButtonClass*> ShiftBusClass::getPressedButtons() const
{
    std::vector<ShiftButtonClass*> pressed;

    for (auto& button : _buttonsList)
    {
        if (button->isPressed())
        {
            pressed.push_back(button);
        }
    }

    return pressed;
}


bool ShiftBusClass::getInput(uint8_t chip, uint8_t bit) const
{
    if (!_ready || chip >= _config.chipCount165 || bit > 7)
    {
        return false;
    }

    return ((_inBuffer[chip] >> bit) & 0x01) != 0;
}


uint8_t ShiftBusClass::getInputByte(uint8_t chip) const
{
    if (!_ready || chip >= _config.chipCount165)
    {
        return 0;
    }

    return _inBuffer[chip];
}


void ShiftBusClass::setOutput(uint8_t chain, uint8_t chip, uint8_t bit, bool value)
{
    if (!_ready || chain >= _config.chainCount595 ||
        chip >= _config.chain595[chain].chipCount || bit > 7)
    {
        return;
    }

    _lock();

    if (value)
    {
        _outBuffer[chain][chip] |= (uint8_t)(1u << bit);
    }
    else
    {
        _outBuffer[chain][chip] &= (uint8_t)~(1u << bit);
    }

    writeOutputs();

    _unlock();
}


void ShiftBusClass::setOutputByte(uint8_t chain, uint8_t chip, uint8_t value)
{
    if (!_ready || chain >= _config.chainCount595 || chip >= _config.chain595[chain].chipCount)
    {
        return;
    }

    _lock();

    _outBuffer[chain][chip] = value;
    writeOutputs();

    _unlock();
}


void ShiftBusClass::setOutputWord(uint8_t chain, uint16_t value)
{
    if (!_ready || chain >= _config.chainCount595)
    {
        return;
    }

    _lock();

    for (uint8_t chip = 0; chip < _config.chain595[chain].chipCount && chip < 2; ++chip)
    {
        _outBuffer[chain][chip] = (uint8_t)(value >> (chip * 8));
    }

    writeOutputs();

    _unlock();
}


bool ShiftBusClass::getOutput(uint8_t chain, uint8_t chip, uint8_t bit) const
{
    if (!_ready || chain >= _config.chainCount595 ||
        chip >= _config.chain595[chain].chipCount || bit > 7)
    {
        return false;
    }

    return ((_outBuffer[chain][chip] >> bit) & 0x01) != 0;
}


uint16_t ShiftBusClass::getOutputWord(uint8_t chain) const
{
    uint16_t value = 0;

    if (!_ready || chain >= _config.chainCount595)
    {
        return value;
    }

    for (uint8_t chip = 0; chip < _config.chain595[chain].chipCount && chip < 2; ++chip)
    {
        value |= (uint16_t)_outBuffer[chain][chip] << (chip * 8);
    }

    return value;
}


void ShiftBusClass::allOff(uint8_t chain)
{
    if (!_ready || chain >= _config.chainCount595)
    {
        return;
    }

    _lock();

    std::memset(_outBuffer[chain], 0, sizeof(_outBuffer[chain]));
    writeOutputs();

    _unlock();
}


void ShiftBusClass::setEnabled(uint8_t chain, bool enabled)
{
    if (!_ready || chain >= _config.chainCount595)
    {
        return;
    }

    _lock();

    if (_config.chain595[chain].pinEnable == SHIFTBUS_NO_ENABLE)
    {
        _enabled[chain] = true;   // /OE atado en la placa: siempre activo
        _unlock();
        return;
    }

    _enabled[chain] = enabled;
    gpio_set_level((gpio_num_t)_config.chain595[chain].pinEnable, enabled ? 0 : 1);

    _unlock();
}


bool ShiftBusClass::isEnabled(uint8_t chain) const
{
    if (chain >= _config.chainCount595)
    {
        return false;
    }

    return _enabled[chain];
}


uint8_t ShiftBusClass::getChipCount595(uint8_t chain) const
{
    if (chain >= _config.chainCount595)
    {
        return 0;
    }

    return _config.chain595[chain].chipCount;
}
