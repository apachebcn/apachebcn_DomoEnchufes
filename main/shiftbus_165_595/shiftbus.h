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
 * Bus de chips de desplazamiento: un par CLOCK/LATCH común con una cadena de
 * entradas (74HC165, con sus botones) y/o varias cadenas de salidas (74HC595).
 *
 * INVARIANTE: al compartir CLOCK y LATCH, cualquier operación mueve todos los
 * chips. Por eso readInputs() lee los 165 y reenvía acto seguido todas las
 * cadenas 595, y setOutput*() reescribe la cadena completa.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "./custom/config.h"
#include "shiftbutton.h"


// Valor de pinEnable para una cadena cuyo /OE no lo controla el ESP32
#define SHIFTBUS_NO_ENABLE 0xFF


struct ShiftBusChain595
{
    uint8_t chipCount;      // Nº de chips de la cadena (1..SHIFTBUS_MAX_CHIPS)
    uint8_t pinData;        // SER del primer chip de la cadena
    uint8_t pinEnable;      // /OE, activo a nivel bajo (SHIFTBUS_NO_ENABLE si no se controla)
};

struct ShiftBusConfig
{
    uint8_t pinLoad;        // /PL de los 165 == RCLK de los 595, activo a nivel bajo
    uint8_t pinClock;       // CLK común
    uint8_t chipCount165;   // 0 = sin cadena de entradas
    uint8_t pinData165;     // Q7 del último 165 de la cadena
    bool    activeLow165;   // true: pulsación a GND (se invierte la lectura)
    uint8_t chainCount595;  // 0 = sin cadenas de salida
    ShiftBusChain595 chain595[SHIFTBUS_MAX_CHAINS];
};


class ShiftBusClass
{
    private:
        ShiftBusConfig _config;
        uint8_t _inBuffer[SHIFTBUS_MAX_CHIPS];                       // Un byte por chip 165
        uint8_t _outBuffer[SHIFTBUS_MAX_CHAINS][SHIFTBUS_MAX_CHIPS]; // Un byte por chip 595
        bool _enabled[SHIFTBUS_MAX_CHAINS];
        uint8_t _outBits;                                            // Bits de la cadena 595 más larga
        bool _ready;
        uint16_t _lastLoggedWord[SHIFTBUS_MAX_CHAINS];               // Última traza (0xFFFF = sin traza)

        std::vector<ShiftButtonClass*> _buttonsList;

        SemaphoreHandle_t _mutex;   // Serializa las transacciones del bus entre tareas

        void _lock();
        void _unlock();
        void configurePins();
        void clockPulse();
        void latchPulse();

    public:

        ShiftBusClass();

        // Configura los pines del bus, registra los botones y deja las salidas a 0
        void setup(const ShiftBusConfig& config);

        // Libera el bus: deja los pines en alta impedancia y sin cadenas.
        // Permite habilitar/deshabilitar el bus en caliente (los botones no se
        // borran aquí: ver clearButtons()).
        void stop();

        // Borra los botones registrados (para volver a registrarlos tras un
        // re-setup en caliente).
        void clearButtons();

        // ===================== Entradas (165) =====================
        // Carga los 165, los desplaza, actualiza los botones y restaura las salidas 595
        void readInputs();
        bool getInput(uint8_t chip, uint8_t bit) const;
        uint8_t getInputByte(uint8_t chip) const;

        // ===================== Botones sobre las entradas 165 =====================
        ShiftButtonClass* addButton(uint8_t chip, uint8_t bit, const std::string& name, uint8_t longPressSeconds = 0);
        const std::vector<ShiftButtonClass*>& getAllButtons() const { return _buttonsList; }
        ShiftButtonClass* getButton(size_t index) const;
        ShiftButtonClass* getButtonByName(const std::string& name) const;
        std::vector<ShiftButtonClass*> getPressedButtons() const;
        size_t getButtonCount() const { return _buttonsList.size(); }

        // ===================== Salidas (595) =====================
        // Envía el buffer de todas las cadenas (con latch común)
        void writeOutputs();

        void setOutput(uint8_t chain, uint8_t chip, uint8_t bit, bool value);
        void setOutputByte(uint8_t chain, uint8_t chip, uint8_t value);
        void setOutputWord(uint8_t chain, uint16_t value);

        bool getOutput(uint8_t chain, uint8_t chip, uint8_t bit) const;
        uint16_t getOutputWord(uint8_t chain) const;

        void allOff(uint8_t chain);

        // Habilita/deshabilita una cadena mediante su /OE (true = salidas activas)
        void setEnabled(uint8_t chain, bool enabled);
        bool isEnabled(uint8_t chain) const;

        uint8_t getChipCount165() const { return _config.chipCount165; }
        uint8_t getChainCount595() const { return _config.chainCount595; }
        uint8_t getChipCount595(uint8_t chain) const;

        bool isReady() const { return _ready; }
};
