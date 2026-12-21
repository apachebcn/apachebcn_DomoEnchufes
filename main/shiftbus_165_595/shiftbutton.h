/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Botón conectado a una entrada de la cadena de 165 del bus.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>
#include <string>

#include "./custom/config.h"


class ShiftButtonClass
{
    private:
        uint8_t _chipNum;               // Chip de entrada (0 = primero de la cadena)
        uint8_t _bitNum;                // Entrada del chip (0 = entrada A)
        std::string _name;              // Nombre del botón
        std::string _logTag;            // Tag de log ("BTN1".."BTN12")
        bool _pressed;                  // Estado físico confirmado (tras antirrebote)
        bool _lastRawState;             // Última lectura cruda
        uint8_t _stableSamples;         // Lecturas consecutivas iguales
        bool _longState;                // Pulsación larga en curso
        int64_t _pressTimeMs;           // Marca de tiempo de la pulsación
        bool _debounceInProgress;
        bool _longPressTriggered;
        uint8_t _longPressSeconds;      // 0 = sin pulsación larga
        bool _stateOn;                  // Estado lógico del dispositivo que controla
        int64_t _lastOffMs;             // Instante del último apagado (-1 = ninguno)

        void _logEvent(const char* event);

    public:

        ShiftButtonClass(uint8_t chipNum, uint8_t bitNum, const std::string& name, uint8_t longPressSeconds);

        uint8_t getChipNum() const { return _chipNum; }
        uint8_t getBitNum() const { return _bitNum; }
        const std::string& getName() const { return _name; }

        // Tag de log del botón; lo asigna ShiftBusClass al registrarlo ("BTN1", "BTN2"...)
        void setLogTag(const std::string& logTag) { _logTag = logTag; }
        const std::string& getLogTag() const { return _logTag; }

        // Procesa el estado del botón a partir de la última lectura del bus
        void update(bool rawState);

        bool isPressed() const { return _pressed; }
        bool isLongPress() const { return _longState; }

        // Estado lógico del dispositivo controlado por el botón (web/timers)
        void setStateOn(bool on) { _stateOn = on; }
        bool getStateOn() const { return _stateOn; }
        void toggleStateOn() { _stateOn = !_stateOn; }

        // Anti-chattering: tras apagar el relé hay que esperar SHIFTBUS_MIN_SWITCH_MS
        // antes de poder volver a encenderlo. Encender nunca se bloquea; apagar
        // (acción de seguridad) siempre está permitido y actualiza la marca.
        bool isTurnOnAllowed() const;
        void noteStateChange(bool on);
};
