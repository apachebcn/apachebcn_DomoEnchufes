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

extern const uint16_t CONFIG_VAR_TOTAL_ITEMS;

bool testConfigName(std::string configName);
bool printConfigById(std::string configIdStr);
bool printConfigByName(std::string configName);
bool testConfigValue(const char* configName, std::string& value);
bool setConfigNameValue(const char* configName, std::string& value);
bool setConfigNameCharValue(const char* configName, std::string value);
void setConfigLogLevel(const char* ConfigName, const std::string& level);
