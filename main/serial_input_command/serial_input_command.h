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

class SerialInputCommand
{
    private:

        static std::string _getArgument(const std::string& input, const std::string& command, bool print_required = false);
        static void _printHelp(const std::string coincidence);
        static bool runInputCommand(std::string inputCompleted);

    public:

        static void begin();
        static void input();
        static bool splitArgumentByNameAndValue(const std::string& argument, std::string& configName, std::string& configValue);
};
