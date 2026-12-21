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

#if CONFIG_COMPILE_WITH_NETWORK
#pragma once

    /*
        La URL base del servidor OTA es configurable en tiempo de ejecución:
        variable CFG_OTA_URL (id 185, grupo Network). Si está vacía se usa el
        valor compilado OTA_SERVER_URL_DEFAULT (custom/config.h), que también
        define OTA_FILENAME, OTA_FILE_VERSION y OTA_SERVER_PATH.
    */

    #include <string>

    class OtaUpdate
    {
        private:
            static void _update(const std::string& firmwareURL);
            static const std::string _getVersion(const std::string& firmwareURL);
            static uint16_t _checkUrlExists(const std::string& url);
            // URL base efectiva: CFG_OTA_URL o OTA_SERVER_URL_DEFAULT si está vacía.
            static const std::string _getServerUrl();

        public:
            static const std::string getUrl();
            static uint16_t checkUrl();
            static const std::string getVersionUrl();
            static uint16_t checkUrlVersion();
            static const std::string getVersion();
            static void update();
            static void updateTest();
    };

#endif