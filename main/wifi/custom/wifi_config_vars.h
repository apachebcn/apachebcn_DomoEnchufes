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


#if CONFIG_COMPILE_WITH_NETWORK == 1


bool getConfigWifiEnable();
std::string getConfigWifiHostname();
std::string getConfigWifiSsid();
std::string getConfigWifiPass();
bool getConfigWifiDinamicEnable();
std::string getConfigWifiDinamicIp();
std::string getConfigWifiDinamicMask();
std::string getConfigWifiDinamicGw();
std::string getConfigWifiDinamicDns();

#endif
