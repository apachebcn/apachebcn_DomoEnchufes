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


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <string>
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_system.h"

#include "print_uart/print_uart.h"
#include "eprom.h"

nvs_handle_t MyEprom::handle;
uint16_t MyEprom::saveErrors = 0;
const char* MyEprom::ns = "storage";  // o el namespace que uses

// Claves no encontradas en la última carga (variables sin valor guardado -> default)
static uint32_t s_epromNotFoundCount = 0;

uint32_t MyEprom::getNotFoundCount() { return s_epromNotFoundCount; }
void MyEprom::resetNotFoundCount() { s_epromNotFoundCount = 0; }


NvsStats MyEprom::getStats()
{
    NvsStats result = {};

    nvs_stats_t stats;

    esp_err_t err = nvs_get_stats(NULL, &stats);

    if (err == ESP_OK)
    {
        result.valid = true;
        result.usedEntries = stats.used_entries;
        result.freeEntries = stats.free_entries;
        result.totalEntries = stats.total_entries;
        result.namespaceCount = stats.namespace_count;
    }
    else
    {
        result.valid = false;
    }

    return result;
}


bool MyEprom::begin()
{
    saveErrors = 0;
    esp_err_t err = nvs_open(ns, NVS_READWRITE, &handle);
    if (err != ESP_OK)
    {
        printUart("EEE Eprom: Error al abrir NVS");
        return false;
    }

    NvsStats stats = MyEprom::getStats();

    if (stats.valid)
    {
        printUart("Entradas usadas : %u", stats.usedEntries);
        printUart("Entradas libres : %u", stats.freeEntries);
        printUart("Entradas totales: %u", stats.totalEntries);
        printUart("Namespaces      : %u", stats.namespaceCount);
    }
    return true;
}


void MyEprom::end()
{
    nvs_close(handle);
}


const char* MyEprom::getKey(uint16_t id)
{
    static std::string key;
    key = "cfg_" + std::to_string(id);
    return key.c_str();
}


void MyEprom::saveInt(uint16_t id, int16_t value)
{
    const char* key = getKey(id);
    nvs_set_i16(handle, key, value);
    nvs_commit(handle);
}


std::string MyEprom::loadValueAsBool(uint16_t id, const std::string& default_value, bool* usedDefault)
{
    if (usedDefault) *usedDefault = false;
    const char* key = getKey(id);
    int16_t value = 0;
    esp_err_t err = nvs_get_i16(handle, key, &value);
    if (err != ESP_OK)
    {
        // NOT_FOUND es normal: la variable nunca se guardó -> usar default.
        if (err != ESP_ERR_NVS_NOT_FOUND)
            printUart("EEE Eprom: loadValueAsBool('%s'): %s", key, esp_err_to_name(err));
        else
        {
            s_epromNotFoundCount++;
            if (usedDefault) *usedDefault = true;
        }
        return default_value;
    }
    return value ? "1" : "0";
}


std::string MyEprom::loadValueAsInt(uint16_t id, const std::string& default_value, bool* usedDefault)
{
    if (usedDefault) *usedDefault = false;
    const char* key = getKey(id);
    int16_t value = 0;
    esp_err_t err = nvs_get_i16(handle, key, &value);
    if (err != ESP_OK)
    {
        // NOT_FOUND es normal: la variable nunca se guardó -> usar default.
        if (err != ESP_ERR_NVS_NOT_FOUND)
            printUart("EEE Eprom: loadValueAsInt('%s'): %s", key, esp_err_to_name(err));
        else
        {
            s_epromNotFoundCount++;
            if (usedDefault) *usedDefault = true;
        }
        return default_value;
    }
    return std::to_string(value);
}


std::string MyEprom::loadString(uint16_t id, const std::string& default_value, bool* usedDefault)
{
    if (usedDefault) *usedDefault = false;
    const char* key = getKey(id);
    size_t size = 0;
    esp_err_t err = nvs_get_str(handle, key, nullptr, &size);
    if (err != ESP_OK || size == 0)
    {
        // NOT_FOUND es normal: la variable nunca se guardó -> usar default.
        if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND)
            printUart("EEE Eprom: loadString('%s'): %s", key, esp_err_to_name(err));
        else if (err == ESP_ERR_NVS_NOT_FOUND)
        {
            s_epromNotFoundCount++;
            if (usedDefault) *usedDefault = true;
        }
        return default_value;
    }

    std::string result(size - 1, '\0'); // size includes null terminator
    err = nvs_get_str(handle, key, &result[0], &size);
    if (err != ESP_OK) return default_value;

    return result;
}


void MyEprom::saveAsBool(uint16_t id, const std::string& value, bool doCommit)
{
    const char* key = getKey(id);
    bool boolValue = (value == "true" || value == "1");
    esp_err_t err = nvs_set_i16(handle, key, boolValue ? 1 : 0);
    if (err != ESP_OK)
    {
        saveErrors++;
        printUart("EEE Eprom: Error al guardar booleano: %s", esp_err_to_name(err));
        return;
    }
    if (!doCommit) return;
    esp_err_t commit_err = nvs_commit(handle);
    if (commit_err != ESP_OK)
    {
        printUart("EEE Eprom: Error al hacer commit sobre booleano: %s", esp_err_to_name(commit_err));
    }
}


void MyEprom::saveAsInteger(uint16_t id, const std::string& value, bool doCommit)
{
    const char* key = getKey(id);
    int16_t intValue = 0;
    bool valid = true;

    for (char c : value)
    {
        if (!isdigit(c) && c != '-' && c != '+')
        {
            valid = false;
            break;
        }
    }
    if (valid)
    {
        intValue = static_cast<int16_t>(atoi(value.c_str()));
    }
    esp_err_t err = nvs_set_i16(handle, key, intValue);
    if (err != ESP_OK)
    {
        saveErrors++;
        printUart("EEE Eprom: Error al guardar entero: %s", esp_err_to_name(err));
        return;
    }
    if (!doCommit) return;
    esp_err_t commit_err = nvs_commit(handle);
    if (commit_err != ESP_OK)
    {
        printUart("EEE Eprom: Error al hacer commit sobre entero: %s", esp_err_to_name(commit_err));
    }
}


void MyEprom::saveString(uint16_t id, const std::string& value, bool doCommit)
{
    const char* key = getKey(id);
    esp_err_t err = nvs_set_str(handle, key, value.c_str());
    if (err != ESP_OK)
    {
        saveErrors++;
        printUart("EEE Eprom: Error al guardar: %s", esp_err_to_name(err));
        return;
    }
    if (!doCommit) return;
    esp_err_t commit_err = nvs_commit(handle);
    if (commit_err != ESP_OK)
    {
        printUart("EEE Eprom: Error al hacer commit sobre string: %s", esp_err_to_name(commit_err));
    }
}


void MyEprom::erase()
{
    nvs_erase_all(handle);
    esp_err_t commit_err = nvs_commit(handle);
    if (commit_err != ESP_OK)
    {
        printUart("EEE Eprom: Error al hacer commit sobre erase: %s", esp_err_to_name(commit_err));
    }
}


void MyEprom::restart()
{
    printUart("WWW Eprom: Reiniciando dispositivo");
    erase();
    vTaskDelay(pdMS_TO_TICKS(500));
    esp_restart();
}

bool MyEprom::commit()
{
    esp_err_t err = nvs_commit(handle);
    if (err != ESP_OK)
    {
        saveErrors++;
        printUart("EEE Eprom: Error en commit: %s", esp_err_to_name(err));
        return false;
    }
    return true;
}

uint16_t MyEprom::getSaveErrors()
{
    return saveErrors;
}
