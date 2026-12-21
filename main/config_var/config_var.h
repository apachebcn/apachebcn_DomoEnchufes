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

#define CONFIG_VALUE_TYPE_BOOLEAN 1
#define CONFIG_VALUE_TYPE_INTEGER 2
#define CONFIG_VALUE_TYPE_STRING 3
#define CONFIG_VALUE_TYPE_TIME 4      // Hora local "HH:MM" (00:00..23:59). Se guarda como texto


struct configVarMemStruct
{
    uint16_t id;
    uint8_t type;  // 0=BOOL, 1=INT, 2=STRING
    int16_t min;
    int16_t max;
    const char* name;
    const char* groupTitle;
    std::string value;
    std::string defaultValue;
};

class ConfigVar
{
    protected:

        static void _sumConfigVarNum(int16_t max);
        static const char* _getHelp(const char* name);

    private:

        static bool _testNum(int16_t num);
        static bool _convertToBool(const char* value);
        static int32_t _convertToInt(const std::string value);
        static float _convertToFloat(const std::string value);

        static uint16_t _globalConfigNumLoaded;
        static uint16_t _varMemLastNum;
        static std::string _getType(uint8_t varType);
        static std::string _applyLimits(const std::string& rawValue, int type, int32_t min, int32_t max);

    public:

        static bool existName(const char* name);
        static uint16_t getTotalLoaded();

        // getters by Num
        static int16_t getNumByName(const char* name);
        static std::string getValueByNum(int16_t num);
        static const char* getNameByNum(int16_t num);

        // gtetters by Name
        static int32_t getIdByName(const char* name);
        static uint8_t getTypeByName(const char* name);
        static std::string getValueByName(const char* name);
        static char* getValueCharByName(const char* name);
        static bool getValueBoolByName(const char* name);
        static int32_t getValueIntByName(const char* name);
        static float getValueFloatByName(const char* name);

        // getters by Id
        static const char* getNameById(int32_t id);
        static uint8_t getTypeById(int32_t id);
        static std::string getValueByIdOrUndefined(int32_t id);

        // setters
        static void addVarRelay(uint8_t relay_num, int32_t config_id_enable, int32_t config_id_name, const char* relay_name, int32_t config_id_force_on, int32_t config_id_time_suspend, int32_t config_id_show_in_home);
        static void addVar(const char* groupTitle, int32_t id, const char* name, int16_t type, const char* defaultValue, int16_t min, int16_t max);
        static bool setValueByNum(int16_t num, const std::string value);
        static bool setValueByName(const char* name, const std::string value);

        static void loadFromEprom();
        static void Reset();
        static void ResetKeepingNetworkValues();
        static void configVarBeforeSave();
        static void save();
        static void printList(bool mode, const std::string coincidence);
        static void printExtendedVar(int16_t num);
        static void printShortVar(int16_t num);
        static void loadMap();
};
