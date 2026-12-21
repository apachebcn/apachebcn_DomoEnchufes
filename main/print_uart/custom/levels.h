/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-12-05
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#pragma once

#include <cstring>
#include <string>
#include "config_var/config_var.h"

#define LOG_TAG_BUTTONS    "SHIFTBUS"   // bus del panel (botones/LEDs)
#define LOG_TAG_RELAYS     "RELAYS"     // 595 de relés de la placa main
#define LOG_BUTTON_COUNT   13           // CFG_LOG_LEVEL_BTN1..BTN13

/**
 * @brief Nivel de log del bus de botones y de los relés.
 *
 * No tienen variable propia: se rigen por el MÁXIMO de los CFG_LOG_LEVEL_BTN<n>.
 * Así, activando el debug de UN botón se ven las trazas del bus, y se imprimen
 * una sola vez por cambio (no una línea por botón).
 *
 * Se cachea por CFG_ID, que cambia en cada guardado de configuración: así no se
 * recorren las 13 variables en cada traza (el bus se reescribe a 10 Hz).
 */
inline int8_t anyButtonLogLevel()
{
    static int32_t cachedCfgId = -1;
    static int8_t  cachedLevel = -1;

    const int32_t cfgId = ConfigVar::getValueIntByName("CFG_ID");

    if (cachedLevel < 0 || cfgId != cachedCfgId)
    {
        cachedCfgId = cfgId;
        cachedLevel = 0;

        for (int n = 1; n <= LOG_BUTTON_COUNT; ++n)
        {
            const std::string name = "CFG_LOG_LEVEL_BTN" + std::to_string(n);
            const int8_t level = static_cast<int8_t>(ConfigVar::getValueIntByName(name.c_str()));

            if (level > cachedLevel)
            {
                cachedLevel = level;
            }
        }
    }

    return cachedLevel;
}

/**
 * @brief Obtiene el nivel de log configurado para un módulo específico
 * 
 * @param LOG_TAG Tag del módulo (ej: "NETWORK", "BTN1".."BTN13", "SHIFTBUS", "RELAYS")
 * @return int8_t Nivel de log configurado, o -1 si el tag no está registrado
 */
inline int8_t getModuleLogLevel(const char* LOG_TAG)
{
    // Trazas del bus de botones y de los relés: dependen de los botones
    if (strcmp(LOG_TAG, LOG_TAG_BUTTONS) == 0 || strcmp(LOG_TAG, LOG_TAG_RELAYS) == 0)
    {
        return anyButtonLogLevel();
    }

    if (strcmp(LOG_TAG, "NETWORK") == 0)
    {
        #if CONFIG_COMPILE_WITH_NETWORK == 1
            return ConfigVar::getValueIntByName("CFG_LOG_LEVEL_NETWORK");
        #else
            return -1;
        #endif
    }

    // Un nivel por botón del panel: el tag "BTN<n>" usa "CFG_LOG_LEVEL_BTN<n>"
    // (los define ShiftBus al registrar cada botón)
    if (strncmp(LOG_TAG, "BTN", 3) == 0)
    {
        std::string configName = std::string("CFG_LOG_LEVEL_") + LOG_TAG;
        return static_cast<int8_t>(ConfigVar::getValueIntByName(configName.c_str()));
    }

    // Si el tag no está registrado, retorna -1
    // Si el tag quedar fuera de las condiciones de compilación, retorno 9
    return -1;
}
