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


#if CONFIG_COMPILE_WITH_NETWORK == 1


#include <string>
#include "config_var/config_var.h"

bool getConfigWifiEnable()
{
    return ConfigVar::getValueBoolByName("CFG_NETWORK_WIFI_ENABLE");
}


std::string getConfigWifiHostname()
{
    return ConfigVar::getValueByName("CFG_NETWORK_HOSTNAME");
}

std::string getConfigWifiSsid()
{
    return ConfigVar::getValueByName("CFG_NETWORK_WIFI_SSID");
}


std::string getConfigWifiPass()
{
    return ConfigVar::getValueByName("CFG_NETWORK_WIFI_PASSWORD");
}


bool getConfigWifiDinamicEnable()
{
    return ConfigVar::getValueBoolByName("CFG_NETWORK_DINAMIC_ENABLE");
}


std::string getConfigWifiDinamicIp()
{
    return ConfigVar::getValueByName("CFG_NETWORK_DINAMIC_IP");
}


std::string getConfigWifiDinamicMask()
{
    return ConfigVar::getValueByName("CFG_NETWORK_DINAMIC_MASK");
}


std::string getConfigWifiDinamicGw()
{
    return ConfigVar::getValueByName("CFG_NETWORK_DINAMIC_GATEWAY");
}


std::string getConfigWifiDinamicDns()
{
    return ConfigVar::getValueByName("CFG_NETWORK_DINAMIC_DNS");
}

#endif
