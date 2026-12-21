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
 * Escritura de chips 74HC595 (salidas serie -> paralelo).
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"

#include "./custom/config.h"


// Conexionado de los chips 595 (lo define el proyecto en custom/relays595_define.h)
struct Relays595Config
{
    uint8_t chipCount;      // Nº de chips 595 (1..SHIFT595_MAX_CHIPS)
    uint8_t pinLatch;       // RCLK (carga de las salidas), activo a nivel alto
    uint8_t pinClock;       // SRCLK
    uint8_t pinData;        // SER del primer chip de la cadena
    uint8_t pinEnable;      // /OE (salidas), activo a nivel bajo
};

// Salida física de un chip 595 (chip 0 = primero de la cadena, bit 0 = QA)
struct Relays595Output
{
    uint8_t chip;
    uint8_t bit;
};


/**
 * Escribe 1 o varios chips 595 encadenados.
 * Numeración: chip 0 es el primero de la cadena y bit 0 es la salida QA de cada chip.
 */
class Relays595Class
{
    private:
        Relays595Config _config;
        uint8_t _buffer[SHIFT595_MAX_CHIPS];    // Un byte por chip (bit 0 = QA)
        bool _ready;
        bool _enabled;
        bool _inhibited;        // Pruebas: el hardware recibe ceros, el estado lógico se conserva
        uint16_t _lastLoggedWord;   // Última traza de write() (0xFFFF = sin traza)
        SemaphoreHandle_t _mutex;   // Serializa las escrituras entre tareas

        void _lock();
        void _unlock();
        void clockPulse();
        void shiftOut(uint8_t value);
        void latch();

    public:

        Relays595Class();

        // Configura los pines de los chips y deja todas las salidas a 0
        void setup();

        // Envía el buffer interno a la cadena
        void write();

        // Estado de una salida concreta (se aplica al hardware)
        void setBit(uint8_t chip, uint8_t bit, bool value);
        void setByte(uint8_t chip, uint8_t value);

        // Relés numerados 1..RL595_RELAY_COUNT: cada uno se traduce a su salida
        // física con RL595_RELAY_OUTPUT_TABLE (custom/relays595_define.h)
        void setRelay(uint8_t relay, bool value);

        // Valor binario de los relés (bit 0 = RELAY1 ... bit 11 = RELAY12)
        void setWord(uint16_t value);
        uint16_t getWord() const;

        // Relé (1..RL595_RELAY_COUNT) conectado a una salida física; 0 si ninguna
        static uint8_t getRelayForOutput(uint8_t chip, uint8_t bit);

        // Apaga todas las salidas
        void allOff();

        // Habilita/deshabilita las salidas mediante /OE (true = salidas activas)
        void setEnabled(bool enabled);

        // Pruebas (CFG_INHIBITE_RELAYS): con true la cadena recibe todo a 0 y los
        // relés no conmutan, pero el estado lógico (_buffer) y getWord() no cambian.
        void setInhibited(bool inhibited);
        bool isInhibited() const { return _inhibited; }

        // Estado de una salida en el buffer (último valor escrito)
        bool getBit(uint8_t chip, uint8_t bit) const;
        uint8_t getByte(uint8_t chip) const;

        uint8_t getChipCount() const { return _config.chipCount; }

        bool isEnabled() const { return _enabled; }

        bool isReady() const { return _ready; }
};

extern Relays595Class Relays595;
