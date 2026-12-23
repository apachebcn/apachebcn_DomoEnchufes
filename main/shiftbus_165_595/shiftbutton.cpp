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

#include "esp_timer.h"

#include "print_uart/print_uart.h"
#include "shiftbutton.h"
#include "./custom/shiftbus_actions.h"


ShiftButtonClass::ShiftButtonClass(uint8_t chipNum, uint8_t bitNum, const std::string& name, uint8_t longPressSeconds)
    : _chipNum(chipNum),
      _bitNum(bitNum),
      _name(name),
      _logTag(),
      _pressed(false),
      _lastRawState(false),
      _stableSamples(0),
      _longState(false),
      _pressTimeMs(0),
      _debounceInProgress(false),
      _longPressTriggered(false),
      _longPressSeconds(longPressSeconds),
      _stateOn(false),
      _lastOffMs(-1)
{
}


void ShiftButtonClass::update(bool newState)
{
    // ---- Antirrebote: se exigen N lecturas consecutivas con el mismo nivel ----
    if (newState != _lastRawState)
    {
        _lastRawState = newState;
        _stableSamples = 1;
    }
    else if (_stableSamples < SHIFTBUS_DEBOUNCE_SAMPLES)
    {
        _stableSamples++;
    }

    const bool confirmed = (_stableSamples >= SHIFTBUS_DEBOUNCE_SAMPLES);

    if (!confirmed || newState == _pressed)
    {
        // Aún rebotando o sin cambio real: sólo puede dispararse la pulsación larga
    }
    else
    {
        _pressed = newState;

        if (_pressed)
        {
            _debounceInProgress = true;
            _pressTimeMs = esp_timer_get_time() / 1000;   // ms
            _longPressTriggered = false;

            _logEvent("presionado");

            button_pressed_action(getName());

            // Sin pulsación larga: la acción corta se ejecuta al pulsar.
            // Con pulsación larga: se espera a soltar para confirmarla.
            if (_longPressSeconds == 0)
            {
                button_short_closed_action(getName());
            }
        }
        else
        {
            _debounceInProgress = false;

            _logEvent(_longState ? "soltado (tras pulsación larga)" : "soltado");

            if (_longState)
            {
                _longState = false;
                button_long_opened_action(getName());
            }
            else if (_longPressSeconds > 0)
            {
                button_short_closed_action(getName());
            }

            _longPressTriggered = false;
        }
    }

    const int64_t elapsedMs = (esp_timer_get_time() / 1000) - _pressTimeMs;

    if (_debounceInProgress && _pressed && !_longPressTriggered && _longPressSeconds > 0 &&
        (elapsedMs >= (static_cast<int64_t>(_longPressSeconds) * 1000)))
    {
        _longPressTriggered = true;
        _longState = true;

        _logEvent("presionado largo");
        if (!_logTag.empty())
        {
            printUartI(_logTag.c_str(), "%s: pulsación larga detectada a los %d ms (configurado %u ms)",
                       _name.c_str(), (int)elapsedMs, (unsigned)(_longPressSeconds * 1000u));
        }

        button_long_closed_action(getName());
    }
}


// Tiempo mínimo tras apagar antes de poder volver a encender este relé:
// una ráfaga de pulsaciones (web o pulsador) no puede hacerlo oscilar.
bool ShiftButtonClass::isTurnOnAllowed() const
{
    if (_lastOffMs < 0) return true;

    const int64_t nowMs = esp_timer_get_time() / 1000;
    return (nowMs - _lastOffMs) >= static_cast<int64_t>(SHIFTBUS_MIN_SWITCH_MS);
}


void ShiftButtonClass::noteStateChange(bool on)
{
    if (!on)
    {
        _lastOffMs = esp_timer_get_time() / 1000;
    }
}


void ShiftButtonClass::_logEvent(const char* event)
{
    if (_logTag.empty()) return;

    printUartI(_logTag.c_str(), "%s: %s [chip: %d, bit: %d]", _name.c_str(), event, _chipNum, _bitNum);
}
