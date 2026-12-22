/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-15
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * LEDs conectados a una cadena de 595 del bus (salidas serie -> paralelo).
 *
 * Los LEDs del panel no cuelgan de las salidas en orden: cada LED lógico n cuelga
 * de un bit concreto de la cadena, definido por el mapa que se pasa a setup()
 * (ver SB_PANEL_LED_BITS en custom/shiftbus_define.h). Sin mapa, LED n = bit n-1.
 * El estado se aplica reescribiendo la cadena completa, igual que cualquier otra
 * salida del bus.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>

#include "./custom/config.h"
#include "shiftbus.h"


class ShiftLedsClass
{
    private:
        ShiftBusClass* _bus;
        uint8_t _chain;             // Cadena 595 del bus donde cuelgan los LEDs
        uint8_t _count;             // Nº de LEDs (1..16)
        uint8_t _ledBits[16];       // LED lógico n -> bit de la cadena (_ledBits[n-1])
        uint16_t _usedMask;         // Bits de la cadena que usan los LEDs
        uint16_t _word;             // Estado físico de la cadena (bit 0 = QA del primer 595)
        uint16_t _applied;          // Último valor enviado a la cadena
        bool _overrideActive;       // Fuerza las salidas (pruebas)
        uint16_t _overrideMask;     // Valor forzado cuando _overrideActive
        bool _ready;

        uint8_t _bitOf(uint8_t led) const;
        void _write();

    public:

        ShiftLedsClass();

        // Deja todos los LEDs apagados en la cadena indicada.
        // ledBits: mapa LED lógico 1..count -> bit de la cadena (nullptr = LED n = bit n-1).
        void setup(ShiftBusClass& bus, uint8_t chain, uint8_t count,
                   const uint8_t* ledBits = nullptr);

        // led 1..count; el estado se aplica al hardware
        void set(uint8_t led, bool on);
        bool get(uint8_t led) const;
        void setAll(bool on);
        // Palabra física de la cadena (bit 0 = QA del primer 595), sin pasar por el mapa
        void setWord(uint16_t mask);
        uint16_t getWord() const { return _word; }

        // Fuerza todas las salidas sin tocar el estado lógico (pruebas)
        void setOverride(bool on);
        void clearOverride();
        bool isOverride() const { return _overrideActive; }

        // Prueba visual no bloqueante: encender / apagar todos los LEDs
        void testOn();
        void testOff();

        // Prueba visual bloqueante: todos los LEDs encendidos durante durationMs y luego apagados
        void test(uint16_t durationMs);

        uint8_t getChain() const { return _chain; }
        uint8_t getCount() const { return _count; }
        bool isReady() const { return _ready; }
};
