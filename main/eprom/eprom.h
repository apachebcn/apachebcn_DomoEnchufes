/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Termostato diferencial' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#pragma once


#include <string>
#include "nvs_flash.h"
#include "nvs.h"

struct NvsStats
{
    bool valid;

    size_t usedEntries;
    size_t freeEntries;
    size_t totalEntries;
    size_t namespaceCount;
};


class MyEprom {
public:
    static NvsStats getStats();
    static bool begin();
    static void end();
    static const char* getKey(uint16_t id);
    static void saveInt(uint16_t id, int16_t value);
    static std::string loadValueAsBool(uint16_t id, const std::string& default_value, bool* usedDefault = nullptr);
    static std::string loadValueAsInt(uint16_t id, const std::string& default_value, bool* usedDefault = nullptr);
    static std::string loadString(uint16_t id, const std::string& default_value = "", bool* usedDefault = nullptr);
    static uint32_t getNotFoundCount();      // claves no encontradas en la última carga
    static uint16_t getSaveErrors();         // errores de escritura desde el último begin()
    static void resetNotFoundCount();
    // commit = false permite encadenar muchas escrituras y hacer un solo nvs_commit
    // (guardar 128 variables con 128 commits bloquea el flash varios segundos).
    static void saveAsBool(uint16_t id, const std::string& value, bool doCommit = true);
    static void saveAsInteger(uint16_t id, const std::string& value, bool doCommit = true);
    static void saveString(uint16_t id, const std::string& value, bool doCommit = true);
    static bool commit();
    static void erase();
    static void restart();

private:
    static nvs_handle_t handle;
    static const char* ns;
    static uint16_t saveErrors;
};
