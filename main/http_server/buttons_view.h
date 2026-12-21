/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Modelo de los botones (configuración + estado) para las páginas web.
 */
#include "CONFIG.h"
#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <cstdint>
#include <string>


namespace ButtonsView
{
    // Nº de botones gestionados (coincide con los registrados en shiftbus_165_595/custom)
    constexpr uint8_t BUTTONS_VIEW_TOTAL = 12;

    struct ButtonView
    {
        uint8_t n;                  // 1..BUTTONS_VIEW_TOTAL
        bool enabled;               // CFG_BUTTONn_ENABLE
        std::string name;           // CFG_BUTTONn_NAME (con fallback "Botón n")
        std::string propagate;      // CFG_BUTTONn_LONG_PRESS_PROPAGATE (12 bits)
        bool timerOnEnable;         // CFG_BUTTONn_TIMER_ON_ENABLE
        std::string timerOnDays;    // CFG_BUTTONn_TIMER_ON_DAYS (7 bits)
        std::string timerOnTime;    // CFG_BUTTONn_TIMER_ON_TIME (HH:MM)
        bool timerOffEnable;        // CFG_BUTTONn_TIMER_OFF_ENABLE
        std::string timerOffDays;   // CFG_BUTTONn_TIMER_OFF_DAYS (7 bits)
        std::string timerOffTime;   // CFG_BUTTONn_TIMER_OFF_TIME (HH:MM)
        bool state;                 // Estado lógico actual del botón
        uint32_t onSeconds;         // Segundos encendido (0 si está apagado)
    };

    // Lee la configuración y el estado de un botón (n = 1..BUTTONS_VIEW_TOTAL)
    ButtonView get(uint8_t n);

    // Devuelve un array JSON con los 12 botones, para inyectar en los modelos JS
    std::string toJson();

    // Estado de los 12 ENABLE como cadena de bits ("101100000000"), para diagnóstico
    std::string enablesDigest();
}

#endif // CONFIG_COMPILE_WITH_NETWORK
