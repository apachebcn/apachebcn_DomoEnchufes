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

#include <cmath>
#include <cstring>
#include <cstdlib>
#include "print_uart/print_uart.h"

#include "config_var/config_var.h"
#include "ota_update/custom/config.h"
#include "VERSION.h"
#include "helpers.h"


std::string vpsAssetsServerUrl()
{
	std::string url = ConfigVar::getValueByName("CFG_VPS_SERVER_ASSETS");
	if (url.empty())
	{
		url = VPS_SERVER_ASSETS_DEFAULT;
	}
	return url;
}


std::string vpsAssetUrl(const std::string& path)
{
	return vpsAssetsServerUrl() + path + "?v=" VERSION;
}


#if CONFIG_COMPILE_WITH_NETWORK == 1
std::string otaFirmwareUrl()
{
	std::string url = ConfigVar::getValueByName("CFG_OTA_URL");
	if (url.empty())
	{
		url = OTA_SERVER_URL_DEFAULT;
	}

	// Sin '/' final en la base y sin duplicar la '/' del path.
	size_t end = url.find_last_not_of('/');
	url.erase(end == std::string::npos ? 0 : end + 1);

	std::string path = OTA_SERVER_PATH;
	if (path.empty())
	{
		return url;
	}
	if (path[0] != '/')
	{
		url += '/';
	}
	return url + path;
}
#endif


std::string replaceMaskConfigName(const char* mask, uint8_t itemNum)
{
	char buffer[64];
	snprintf(buffer, sizeof(buffer), mask, itemNum);
	return std::string(buffer);
}


std::string replaceMaskConfigName(const char* mask, uint8_t itemNum1, uint8_t itemNum2)
{
	char buffer[64];
	snprintf(buffer, sizeof(buffer), mask, itemNum1, itemNum2);
	return std::string(buffer);
}


bool getConfigBoolItem(const char* configName, uint8_t itemNum)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum);


// printUart("getConfigBoolItem: %s, result=%d", finalConfigName.c_str(), ConfigVar::getValueBoolByName(finalConfigName.c_str()));


	return ConfigVar::getValueBoolByName(finalConfigName.c_str());
}


bool getConfigBoolItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum1, itemNum2);
	return ConfigVar::getValueBoolByName(finalConfigName.c_str());
}


int16_t getConfigIntItem(const char* configName, uint8_t itemNum)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum);
	return ConfigVar::getValueIntByName(finalConfigName.c_str());
}


int16_t getConfigIntItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum1, itemNum2);
	return ConfigVar::getValueIntByName(finalConfigName.c_str());
}


float getConfigFloatItem(const char* configName, uint8_t itemNum)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum);
	return ConfigVar::getValueFloatByName(finalConfigName.c_str());
}


float getConfigFloatItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum1, itemNum2);
	return ConfigVar::getValueFloatByName(finalConfigName.c_str());
}


std::string getConfigStringItem(const char* configName, uint8_t itemNum)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum);
	return ConfigVar::getValueByName(finalConfigName.c_str());
}


std::string getConfigStringItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum1, itemNum2);
	return ConfigVar::getValueByName(finalConfigName.c_str());
}


char* getConfigCharItem(const char* configName, uint8_t itemNum)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum);
	return ConfigVar::getValueCharByName(finalConfigName.c_str());
}


char* getConfigCharItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2)
{
	std::string finalConfigName = replaceMaskConfigName(configName, itemNum1, itemNum2);
	return ConfigVar::getValueCharByName(finalConfigName.c_str());
}


/*
//	OTROS
*/

bool helperStringEndsWith(const std::string& str, const std::string& suffix)
{
	if (str.size() < suffix.size())
		return false;

	return str.compare(str.size() - suffix.size(), suffix.size(), suffix) == 0;
}
