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


#include <string>
#include <cstring>
#include <cstdint>

#include "print_uart/print_uart.h"
#include "config_var/config_var.h"
#include "serial_input_command/serial_input_command.h"
#include "common_functions.h"

extern const uint16_t CONFIG_VAR_TOTAL_ITEMS;


bool testConfigName(std::string configName)
{
	if (configName.empty())
	{
		printUart("EEE configName vacío");
		return false;
	}
	// Verifica si hay símbolos o espacios no permitidos
	for (char c : configName)
	{
		if (!std::isalnum(static_cast<unsigned char>(c)) && c != '_' && c != '-')
        {
			printUart("EEE configName contiene símbolos o espacios no permitidos");
			return false;
		}
	}
	return true;
}


bool printConfigById(std::string configIdStr)
{
    if (!isNumeric(configIdStr))
    {
        printUart("EEE ID no es numérico: %s", configIdStr.c_str());
        return false;
    }
    int16_t configId = std::stoi(configIdStr);
    const char* configName = ConfigVar::getNameById(configId);
    if (configName == nullptr || strlen(configName) == 0)
    {
        printUart("EEE Nombre de variable no encontrado para ID: %d", configId);
        return false;
    }
    std::string value = ConfigVar::getValueByIdOrUndefined(configId);
    if (value == "undefined")
    {
        printUart("EEE Valor de variable no definido para ID: %d", configId);
        return false;
    }
    printUart("III Variable '%s' = '%s'", configName, value.c_str());
    return true;
}


bool printConfigByName(std::string configName)
{
    if (!testConfigName(configName))
    {
        printUart("EEE ERROR AL OBTENER NOMBRE/VALOR");
        return false;
    }

    std::string value = ConfigVar::getValueByName(configName.c_str());
    if (value == "undefined")
    {
        printUart("EEE ESTA VARIABLE NO EXISTE");
        return false;
    }
    printUart("III Variable '%s' = '%s'", configName.c_str(), value.c_str());
    return true;
}


bool testConfigValue(const char* configName, std::string& value)
{
	uint8_t configType = ConfigVar::getTypeByName(configName);
	if (configType == CONFIG_VALUE_TYPE_BOOLEAN)
	{
		if (value == "1" || value == "0") return true;
        value = "0";
        printUart("EEE VALOR BOOLEANO INCORRECTO (usar '1' o '0')");
        return false;
	}
	if (configType == CONFIG_VALUE_TYPE_INTEGER)
	{
		if (isNumeric(value)) return true;
        value = "0";
        printUart("EEE VALOR ENTERO INCORRECTO (usar un número válido)");
        return false;
	}
    return true;
}


bool setConfigNameValue(const char* configName, std::string& value)
{
	if (!ConfigVar::existName(configName))
	{
		printUart("EEE ESTA VARIABLE NO EXISTE");
		return false;
	}
    if (!testConfigValue(configName, value))
    {
        return false;
    }
    printUart("CCC Asignando a variable '%s' el valor '%s'", configName, value.c_str());
    printUart("WWW Recuerda que si no guardas la configuración se perderá al reiniciar");
    ConfigVar::setValueByName(configName, value);
    return true;
}


bool setConfigNameCharValue(const char* configName, std::string value)
{
    return setConfigNameValue(configName, value);
}

void setConfigLogLevel(const char* ConfigName, const std::string& level)
{
    if (level == "0" || level == "1" || level == "2" || level == "3" || level == "4")
	{
        setConfigNameCharValue(ConfigName, level);
    }
	else
	{
        printUart("EEE Argumento inválido. Usa 0, 1, 2, 3 o 4.");
    }
}
