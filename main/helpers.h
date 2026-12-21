/**
 * @file helpers.h
 * @brief Funciones auxiliares para acceso a configuración por máscara.
 * @author Pedro Reina Rojas
 * @date 2025-07-28
 */

#pragma once

#include <string>
#include <cstdint>

// ============================
//  FUNCIONES DE UTILIDAD (reemplazo de máscaras y acceso a ConfigVar)
// ============================

// Reemplaza %d por un número
std::string replaceMaskConfigName(const char* mask, uint8_t itemNum);

// Reemplaza dos %d por dos números
std::string replaceMaskConfigName(const char* mask, uint8_t itemNum1, uint8_t itemNum2);

// Lee un valor booleano con un solo número en la máscara
bool getConfigBoolItem(const char* configName, uint8_t itemNum);

// Lee un valor booleano con dos números en la máscara
bool getConfigBoolItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2);

// Lee un valor entero con un solo número
int16_t getConfigIntItem(const char* configName, uint8_t itemNum);

// Lee un valor entero con dos números
int16_t getConfigIntItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2);

// Lee un valor flotante con un solo número
float getConfigFloatItem(const char* configName, uint8_t itemNum);

// Lee un valor flotante con dos números
float getConfigFloatItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2);

// Lee un valor string con un solo número
std::string getConfigStringItem(const char* configName, uint8_t itemNum);

// Lee un valor string con dos números
std::string getConfigStringItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2);

// Lee un valor char* con un solo número (¡cuidado! retorna puntero a interno)
char* getConfigCharItem(const char* configName, uint8_t itemNum);

// Lee un valor char* con dos números (¡cuidado! retorna puntero a interno)
char* getConfigCharItem(const char* configName, uint8_t itemNum1, uint8_t itemNum2);

// Utilidad para strings (no relacionada con configuración)
bool helperStringEndsWith(const std::string& str, const std::string& suffix);

#if CONFIG_COMPILE_WITH_NETWORK == 1
    // Carpeta del firmware para mostrar en la web: CFG_OTA_URL (o
    // OTA_SERVER_URL_DEFAULT si está vacía) + OTA_SERVER_PATH, sin '//'.
    std::string otaFirmwareUrl();
#endif

// URL de un asset del VPS ya resuelta (sin placeholders). Para etiquetas que se
// construyen en runtime (p. ej. PAGE_CSS_TAG), donde el token %C_184% ya no se
// sustituiría por haberse procesado antes esa variable.
//   vpsAssetUrl("/css/home.css") -> "http://.../assets/css/home.css?v=..."
std::string vpsAssetUrl(const std::string& path);
