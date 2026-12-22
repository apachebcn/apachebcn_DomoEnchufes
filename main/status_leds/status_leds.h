/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * LEDs de estado cableados directamente a un GPIO cada uno (no van por el bus 595):
 *  - POWER: siempre encendido mientras el equipo tenga alimentación.
 *  - WIFI:  testigo del WiFi (encendido = conectado).
 *  - OTA:   encendido mientras se descarga una actualización OTA.
 *
 * Cada LED es un estado fijo (encendido/apagado).
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>


struct StatusLedsConfig
{
    uint8_t pinPower;   // LED de alimentación (siempre encendido)
    uint8_t pinWifi;    // Testigo del WiFi
    uint8_t pinOta;     // Testigo de la descarga OTA
};


class StatusLedsClass
{
    private:
        StatusLedsConfig _config;
        bool _ready;

        void _write(uint8_t pin, bool on);

    public:

        StatusLedsClass();

        // Configura los tres GPIO y enciende el LED de alimentación
        void setup(const StatusLedsConfig& config);

        // WiFi conectado / no conectado
        void setWifi(bool on);

        // Descarga OTA en curso
        void setDownloading(bool on);

        // Prueba visual no bloqueante: encender / apagar todos los LEDs
        void testOn();
        void testOff();

        // Prueba visual bloqueante: todos los LEDs encendidos durante durationMs y luego apagados
        void test(uint16_t durationMs);

        bool isReady() const { return _ready; }
};
