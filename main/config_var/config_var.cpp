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


static const char* LOG_TAG __attribute__((unused)) = "CONFIG_VAR";

#include <vector>
#include <string>
#include <algorithm>
#include <cctype>
#include <cstring>
#include <cstdint>
#include <map>


#include "print_uart/print_uart.h"
#include "common_functions.h"
#include "./config_var.h"
#include "./custom/config_var_define.h"
#include "eprom/eprom.h"

extern configVarMemStruct configVarMem[];
extern const char* configVarGroupsNames[];
extern MyEprom eprom;

uint16_t ConfigVar::_globalConfigNumLoaded = 0;
uint16_t ConfigVar::_varMemLastNum = 0;



void ConfigVar::_sumConfigVarNum(int16_t max)
{
    _globalConfigNumLoaded++;
    if (_globalConfigNumLoaded > max)
    {
        printUart("WWW _globalConfigNumLoaded (%d) > max (%d)", _globalConfigNumLoaded, max);
    }
}


bool ConfigVar::_testNum(int16_t num)
{
    if (num < 0 || num > 15000)
    {
        printUart("EEE ConfigVar::_testNum: num fuera de rango '%d'", num);
        return false;
    }
    return true;
}



std::string ConfigVar::_getType(uint8_t varType)
{
    switch (varType)
    {
        case CONFIG_VALUE_TYPE_BOOLEAN:
            return "CONFIG_VALUE_TYPE_BOOLEAN";
        case CONFIG_VALUE_TYPE_INTEGER:
            return "CONFIG_VALUE_TYPE_INTEGER";
        case CONFIG_VALUE_TYPE_STRING:
            return "CONFIG_VALUE_TYPE_STRING";
        case CONFIG_VALUE_TYPE_TIME:
            return "CONFIG_VALUE_TYPE_TIME";
        default:
            return "?";
    }
}


bool ConfigVar::_convertToBool(const char* value)
{
    return std::strcmp(value, "1") == 0;
}


int32_t ConfigVar::_convertToInt(const std::string value)
{
    char* endptr = nullptr;
    int32_t result = std::strtol(value.c_str(), &endptr, 10);
    if (endptr == value.c_str() || *endptr != '\0')
    {
        return 0;
    }
    return result;
}


float ConfigVar::_convertToFloat(const std::string value)
{
    std::string valueCopy = value;
    trim(valueCopy);
    // valueCopy.erase(0, value.find_first_not_of(" \t\n\r"));
    // valueCopy.erase(value.find_last_not_of(" \t\n\r") + 1);
    if (valueCopy.empty()) return 0.0f;
    char* endptr = nullptr;
    float result = std::strtof(valueCopy.c_str(), &endptr);
    if (endptr == valueCopy.c_str() || *endptr != '\0') return 0.0f;
    return result;
}


uint16_t ConfigVar::getTotalLoaded()
{
    return _varMemLastNum;
}


bool ConfigVar::existName(const char* name)
{
    int16_t num = getNumByName(name);
    if (num < 0) return false;
    return true;
}


int16_t ConfigVar::getNumByName(const char* name)
{
    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        if (strcmp(configVarMem[num].name, name) == 0)
        {
            return num;
        }
    }
    printUart("EEE ConfigVar::getNumByName: No existe el nombre '%s'", name);
    return -1;
}


std::string ConfigVar::getValueByNum(int16_t num)
{
    if (!_testNum(num)) return "";
    return configVarMem[num].value;
}


int32_t ConfigVar::getIdByName(const char* name)
{
    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        if (strcmp(configVarMem[num].name, name) == 0)
        {
            return configVarMem[num].id;
        }
    }
    printUart("EEE ConfigVar::getIdByName: No existe el nombre '%s'", name);
    return -1;
}


uint8_t ConfigVar::getTypeByName(const char* name)
{
    int16_t num = ConfigVar::getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getTypeByName: No existe el nombre '%s'", name);
        return 0;
    }
    return configVarMem[num].type;
}


std::string ConfigVar::getValueByName(const char* name)
{
    int16_t num = getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getValueByName: No existe el nombre '%s'", name);
        return "";
    }

    std::string valueStr = configVarMem[num].value;

    // aplicar límite de longitud de texto
    int16_t maxLen = configVarMem[num].max;  // aquí usas 'max' como longitud máxima
    if (maxLen > 0 && valueStr.length() > static_cast<size_t>(maxLen))
    {
        valueStr = valueStr.substr(0, maxLen);
        configVarMem[num].value = valueStr;  // opcional: actualizar en memoria
    }

    return valueStr;
}


char* ConfigVar::getValueCharByName(const char* name)
{
    int16_t num = ConfigVar::getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getValueCharByName: No existe el nombre '%s'", name);
        return nullptr;
    }

    std::string& valueStr = configVarMem[num].value;

    int16_t maxLen = configVarMem[num].max;  // usamos 'max' como longitud máxima
    if (maxLen > 0 && valueStr.length() > static_cast<size_t>(maxLen))
    {
        valueStr = valueStr.substr(0, maxLen);
    }

    int16_t minLen = configVarMem[num].min;  // opcional: longitud mínima
    if (minLen > 0 && valueStr.length() < static_cast<size_t>(minLen))
    {
        // rellenar con espacios hasta minLen
        valueStr.append(minLen - valueStr.length(), ' ');
    }

    return (char*)valueStr.c_str();
}


bool ConfigVar::getValueBoolByName(const char* name)
{
    int16_t num = getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getValueBoolByName: No existe el nombre '%s'", name);
        return false;
    }
    const std::string& value = configVarMem[num].value;
    return _convertToBool(value.c_str());
}


int32_t ConfigVar::getValueIntByName(const char* name)
{
    int16_t num = getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getValueIntByName: No existe el nombre '%s'", name);
        return -1;
    }
    std::string value_str = configVarMem[num].value;
    int32_t value = _convertToInt(value_str);
    int32_t min = configVarMem[num].min;
    int32_t max = configVarMem[num].max;
    // max < 0 se interpreta como "sin límite superior" (infinito): no recortar.
    if (max < 0) return value;
    if (min == 0 && max == 0) return value;
    if (min > max) return value;
    if (value < min) value = min;
    if (value > max) value = max;
    return value;
}


float ConfigVar::getValueFloatByName(const char* name)
{
    int16_t num = getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::getValueFloatByName: No existe el nombre '%s'", name);
        return 0;
    }

    std::string value = configVarMem[num].value;
    return _convertToFloat(value);
}


const char* ConfigVar::getNameById(int32_t id)
{
    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        if (configVarMem[num].id == id)
        {
            return configVarMem[num].name;
        }
    }
    printUart("EEE ConfigVar::getNameById: No existe el id '%d'", id);
    return "";
}


const char* ConfigVar::getNameByNum(int16_t num)
{
    if (!_testNum(num))
    {
        printUart("EEE ConfigVar::getNameByNum: No existe el num '%d'", num);
        return "";
    }
    return configVarMem[num].name;
}


uint8_t ConfigVar::getTypeById(int32_t id)
{
    for (int16_t num = 0; num < ConfigVar::_varMemLastNum; num++)
    {
        if (configVarMem[num].id == id)
        {
            return configVarMem[num].type;
        }
    }
    printUart("EEE ConfigVar::getTypeById: No existe el id '%d'", id);
    return 0;
}


std::string ConfigVar::getValueByIdOrUndefined(int32_t id)
{
    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        if (configVarMem[num].id == id)
        {
            return configVarMem[num].value;
        }
    }
    printUart("EEE ConfigVar::getValueByIdOrUndefined: No existe el id '%d'", id);
    return "undefined";
}


void ConfigVar::addVar(
    const char* groupTitle,
    int32_t id,
    const char* name,
    int16_t type,
    const char* defaultValue,
    int16_t min,
    int16_t max
)
{
    // Protección de límites ANTES de escribir
    if (_globalConfigNumLoaded >= CONFIG_VAR_TOTAL_ITEMS)
    {
        printUart("_EEE ERROR: addVar '%s' (id %d) DESCARTADO: no cabe en configVarMem[] "
                  "(%d >= CONFIG_VAR_TOTAL_ITEMS %d). Sube CONFIG_VAR_TOTAL_ITEMS en "
                  "config_var_define.h",
                  name, static_cast<int>(id), _globalConfigNumLoaded, CONFIG_VAR_TOTAL_ITEMS);
        return;
    }

    // Protección contra punteros nulos
    if (!groupTitle)   groupTitle   = "";
    if (!name)         name         = "";
    if (!defaultValue) defaultValue = "";

    configVarMem[_globalConfigNumLoaded].id         = id;
    configVarMem[_globalConfigNumLoaded].type       = type;
    configVarMem[_globalConfigNumLoaded].min        = min;
    configVarMem[_globalConfigNumLoaded].max        = max;

    // Cadena de grupo: addVar() SIEMPRE recibe un literal ("General", "Network"...),
    // así que se guarda el puntero tal cual. No hace falta copia y
    // el strdup() que había antes gastaba ~3 KB de heap (en PRO) para nada.
    configVarMem[_globalConfigNumLoaded].groupTitle = groupTitle;

    // Nombre: aquí SÍ hace falta copia, porque addVarRelay() lo construye en un
    // buffer local con sprintf() (los 14 x 5 = 70 nombres de relé).
    configVarMem[_globalConfigNumLoaded].name = strdup(name);

    // Valores: son std::string, así que la asignación ya copia (con SSO para las
    // cadenas cortas). El strdup() que había antes FILTRABA 2 bloques de heap por
    // variable (~5,8 KB en PRO): el char* devuelto se quedaba sin liberar.
    configVarMem[_globalConfigNumLoaded].value        = defaultValue;
    configVarMem[_globalConfigNumLoaded].defaultValue = defaultValue;

    _sumConfigVarNum(CONFIG_VAR_TOTAL_ITEMS);
}


std::string ConfigVar::_applyLimits(const std::string& rawValue, int type, int32_t min, int32_t max)
{
    switch (type)
    {
        case CONFIG_VALUE_TYPE_BOOLEAN:
        {
            // cualquier cosa distinta de "1" → "0"
            return (rawValue == "1") ? "1" : "0";
        }

        case CONFIG_VALUE_TYPE_INTEGER:
        {
            int32_t val = 0;

            // validar que rawValue es numérico
            if (!rawValue.empty() &&
                std::all_of(rawValue.begin(), rawValue.end(), ::isdigit))
            {
                val = std::atoi(rawValue.c_str()); // seguro, no lanza excepción
            }

            // max < 0 se interpreta como "sin límite superior" (infinito)
            if (max < 0) return std::to_string(val);

            // aplicar límites si están bien definidos
            if (min > 0 && max > 0 && min <= max)
            {
                if (val < min) val = min;
                if (val > max) val = max;
            }

            return std::to_string(val);
        }

        case CONFIG_VALUE_TYPE_STRING:
        {
            std::string val = rawValue;
            if (max > 0 && val.length() > static_cast<size_t>(max))
            {
                val = val.substr(0, max);
            }
            if (min > 0 && val.length() < static_cast<size_t>(min))
            {
                val.append(min - val.length(), ' ');
            }
            return val;
        }

        case CONFIG_VALUE_TYPE_TIME:
        {
            // Formato "HH:MM" (00:00..23:59). Cualquier valor no válido se normaliza a "00:00".
            if (rawValue.size() != 5 || rawValue[2] != ':')
            {
                return "00:00";
            }
            for (size_t i = 0; i < rawValue.size(); i++)
            {
                if (i == 2) continue;
                if (!isdigit(static_cast<unsigned char>(rawValue[i]))) return "00:00";
            }
            int hh = (rawValue[0] - '0') * 10 + (rawValue[1] - '0');
            int mm = (rawValue[3] - '0') * 10 + (rawValue[4] - '0');
            if (hh > 23 || mm > 59) return "00:00";
            return rawValue;
        }

        default:
            return rawValue;
    }
}


bool ConfigVar::setValueByNum(int16_t num, const std::string value)
{
    if (!_testNum(num)) return false;
    configVarMem[num].value = _applyLimits(
        value,
        configVarMem[num].type,
        configVarMem[num].min,
        configVarMem[num].max
    );
    return true;
}


bool ConfigVar::setValueByName(const char* name, const std::string value)
{
    int16_t num = getNumByName(name);
    if (num < 0)
    {
        printUart("EEE ConfigVar::setValueByName: No existe el nombre '%s'", name);
        return false;
    }
    configVarMem[num].value = _applyLimits(
        value,
        configVarMem[num].type,
        configVarMem[num].min,
        configVarMem[num].max
    );
    return true;
}


// Muestra cada variable sin valor guardado en NVS (usa default) con su nombre
// y el valor por defecto que se carga.
static void logEpromDefaultUsed(uint16_t num, bool usedDefault)
{
    if (usedDefault)
    {
        printUart("III Eprom: '%s' no guardada en NVS, usa default '%s'",
                  configVarMem[num].name, configVarMem[num].value.c_str());
    }
}


void ConfigVar::loadFromEprom()
{
    printUart("CCC Cargando Eprom");
    if (!MyEprom::begin())
    {
        printUart("EEE MyEprom::begin");
        return;
    }
    MyEprom::resetNotFoundCount();

    for (uint16_t num = 0; num < _varMemLastNum; num++)
    {
        uint16_t configId = configVarMem[num].id;
        uint8_t configType = configVarMem[num].type;
        if (_varMemLastNum > CONFIG_VAR_TOTAL_ITEMS)
        {
            printUart("❌ ERROR: _varMemLastNum fuera de rango (%d > %d)", _varMemLastNum, CONFIG_VAR_TOTAL_ITEMS);
            return;
        }

        if (configId == 0)
        {
            printUart("⚠️ ConfigVar[%d] tiene id=0. Se omite.", num);
            continue;
        }
        if (configId == 0xFFFF)
        {
            printUart("⚠️ ConfigVar[%d] tiene id inválido (0xFFFF). Se omite.", num);
            continue;
        }

        if (configType == CONFIG_VALUE_TYPE_BOOLEAN)
        {
            bool usedDefault = false;
            configVarMem[num].value = MyEprom::loadValueAsBool(configId, configVarMem[num].value, &usedDefault);
            logEpromDefaultUsed(num, usedDefault);
        }
        else if (configType == CONFIG_VALUE_TYPE_INTEGER)
        {
            bool usedDefault = false;
            configVarMem[num].value = MyEprom::loadValueAsInt(configId, configVarMem[num].value, &usedDefault);
            logEpromDefaultUsed(num, usedDefault);
        }
        else if (configType == CONFIG_VALUE_TYPE_STRING)
        {
            bool usedDefault = false;
            configVarMem[num].value = MyEprom::loadString(configId, configVarMem[num].value, &usedDefault);
            logEpromDefaultUsed(num, usedDefault);
        }
        else if (configType == CONFIG_VALUE_TYPE_TIME)
        {
            bool usedDefault = false;
            configVarMem[num].value = MyEprom::loadString(configId, configVarMem[num].value, &usedDefault);
            logEpromDefaultUsed(num, usedDefault);
        }
        else
        {
            printUart("⚠️ ConfigVar[%d] tiene tipo desconocido: %d", num, configType);
        }
    }
    MyEprom::end();
    uint32_t notFound = MyEprom::getNotFoundCount();
    printUart("✅ Eprom cargada. Total variables: %d, Max: %d (%u sin valor guardado, usan default)",
              _varMemLastNum, CONFIG_VAR_TOTAL_ITEMS, notFound);
}


void ConfigVar::Reset()
{
    printUart("CCC Reseteando valores");
    for (uint16_t num = 0; num < _varMemLastNum; num++)
    {
        configVarMem[num].value = configVarMem[num].defaultValue;
    }
    save();
}


void ConfigVar::ResetKeepingNetworkValues()
{
    printUart("CCC Reseteando valores (Excepto variables de Red)");
    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        // Se conservan por GRUPO (los ids de botones también son >= 1000)
        const char* group = configVarMem[num].groupTitle;
        if (group && (std::strcmp(group, "Network") == 0 || std::strcmp(group, "Webserver") == 0)) continue;
        configVarMem[num].value = configVarMem[num].defaultValue;
    }
    
    save();
}


void ConfigVar::configVarBeforeSave()
{
	int32_t config_id = ConfigVar::getValueIntByName("CFG_ID");
	// Rotar: si se pasa del máximo (desborde int32), volver al mínimo (0)
	// en vez de dejar el contador en negativo/saturado.
	if (config_id >= INT32_MAX)
	{
		config_id = 0;
	}
	else
	{
		config_id++;
	}
	ConfigVar::setValueByName("CFG_ID", std::to_string(config_id));
}


void ConfigVar::save()
{
    if (!MyEprom::begin())
    {
        printUart("EEE MyEprom::begin");
        return;
    }

    printUart("CCC Guardando en EPROM configuración actual");
    configVarBeforeSave();
    for (uint16_t num = 0; num < _varMemLastNum; num++)
    {
        uint16_t configId = configVarMem[num].id;
        uint8_t configType = configVarMem[num].type;
        // doCommit = false: un único commit al final (128 commits bloquean el flash
        // varios segundos y el navegador puede cortar la petición).
        if (configType == CONFIG_VALUE_TYPE_BOOLEAN)
        {
            MyEprom::saveAsBool(configId, configVarMem[num].value, false);
        }
        if (configType == CONFIG_VALUE_TYPE_INTEGER)
        {
            MyEprom::saveAsInteger(configId, configVarMem[num].value, false);
        }
        if (configType == CONFIG_VALUE_TYPE_STRING)
        {
            MyEprom::saveString(configId, configVarMem[num].value, false);
        }
        if (configType == CONFIG_VALUE_TYPE_TIME)
        {
            MyEprom::saveString(configId, configVarMem[num].value, false);
        }
    }
    MyEprom::commit();
    MyEprom::end();
}


void ConfigVar::printList(bool mode, const std::string coincidence)
{
    std::string coincidenceUpper = coincidence;
    if (!coincidence.empty())
    {
        // Limpiar y convertir a mayúsculas
        coincidenceUpper.erase(0, coincidenceUpper.find_first_not_of(" \t\n\r"));
        coincidenceUpper.erase(coincidenceUpper.find_last_not_of(" \t\n\r") + 1);
        std::transform(coincidenceUpper.begin(), coincidenceUpper.end(), coincidenceUpper.begin(), ::toupper);
    }

    // Mapa para agrupar variables por grupo
    std::map<std::string, std::vector<int16_t>> groups;

    for (int16_t num = 0; num < _varMemLastNum; num++)
    {
        // Obtener nombre y grupo de la variable
        const char* varName = configVarMem[num].name;
        const char* groupName = configVarMem[num].groupTitle;

        if (!varName || strlen(varName) == 0) continue;

        // Aplicar filtro si existe
        if (!coincidenceUpper.empty())
        {
            std::string varnameUpper = varName;
            std::transform(varnameUpper.begin(), varnameUpper.end(), varnameUpper.begin(), ::toupper);
            if (varnameUpper.find(coincidenceUpper) == std::string::npos) continue;
        }

        // Si el grupo es NULL o vacío, usar "Otros"
        std::string groupKey = (groupName && strlen(groupName) > 0) ? groupName : "Otros";
        groups[groupKey].push_back(num);
    }

    // Ordenar cada grupo por ID
    for (auto& group : groups)
    {
        std::sort(group.second.begin(), group.second.end(), [](int16_t a, int16_t b)
		{
            return configVarMem[a].id < configVarMem[b].id;
        });
    }

    // Imprimir los grupos en el orden definido en configVarGroupsNames[]
    // (General, Network, Server Source, ...) y, al final, cualquier grupo
    // que no esté contemplado en esa lista (ej. "Otros").
    auto printGroup = [mode](const std::string& groupName, const std::vector<int16_t>& indices)
	{
        printUart("\n================");
        printUart("%s", groupName.c_str());
        printUart("================");

        for (int16_t num : indices)
        {
            if (mode == 1)
            {
                printExtendedVar(num);
            }
            else
            {
                printShortVar(num);
            }
        }
    };

    for (size_t g = 0; g < CONFIG_VAR_TOTAL_GROUPS; g++)
    {
        auto it = groups.find(configVarGroupsNames[g]);
        if (it != groups.end())
        {
            printGroup(it->first, it->second);
        }
    }

    // Grupos extra (no listados en configVarGroupsNames[]) al final
    for (const auto& group : groups)
    {
        bool inOrderList = false;
        for (size_t g = 0; g < CONFIG_VAR_TOTAL_GROUPS; g++)
        {
            if (group.first == configVarGroupsNames[g])
            {
                inOrderList = true;
                break;
            }
        }
        if (!inOrderList)
        {
            printGroup(group.first, group.second);
        }
    }
}


void ConfigVar::printExtendedVar(int16_t num)
{
    std::string debugMsg = "Num: " + std::to_string(num);
    debugMsg += ", Id: " + std::to_string(configVarMem[num].id);
    debugMsg += ", type: " + _getType(configVarMem[num].type);
    debugMsg += ", Name: " + std::string(configVarMem[num].name);
    debugMsg += ", Value: '" + configVarMem[num].value + "'";
    if (configVarMem[num].type == CONFIG_VALUE_TYPE_INTEGER)
    {
        uint32_t min = configVarMem[num].min;
        uint32_t max = configVarMem[num].max;
        if (min > 0 && max > 0 && max > min)
        {
            debugMsg += ", Value Min: '" + std::to_string(configVarMem[num].min) + "'";
            debugMsg += ", Value Max: '" + std::to_string(configVarMem[num].max) + "'";
        }
    }
    if (configVarMem[num].type == CONFIG_VALUE_TYPE_BOOLEAN)
    {
        uint32_t min = configVarMem[num].min;
        uint32_t max = configVarMem[num].max;
        if (min > 0 && max > 0 && max > min)
        {
            debugMsg += ", Value Min: '" + std::to_string(configVarMem[num].min) + "'";
            debugMsg += ", Value Max: '" + std::to_string(configVarMem[num].max) + "'";
        }
    }
    if (configVarMem[num].type == CONFIG_VALUE_TYPE_STRING || configVarMem[num].type == CONFIG_VALUE_TYPE_TIME)
    {
        uint32_t max = configVarMem[num].max;
        if (max > 0)
        {
            debugMsg += ", Value Lenght Max: '" + std::to_string(configVarMem[num].max) + "'";
        }
    }

    const char* help = _getHelp(configVarMem[num].name);
    if (help && std::strlen(help) > 0)
    {
        debugMsg += " (ayuda: " + std::string(help) + ")";
    }
    printUart("%s", debugMsg.c_str());
}


void ConfigVar::printShortVar(int16_t num)
{
    std::string debugMsg = std::to_string(configVarMem[num].id) + "] ";
    debugMsg += std::string(configVarMem[num].name) + " = '" + configVarMem[num].value + "'";
    const char* help = _getHelp(configVarMem[num].name);
    if (help && std::strlen(help) > 0)
    {
        debugMsg += " (ayuda: " + std::string(help) + ")";
    }
    printUart("%s", debugMsg.c_str());
}
