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
#include <algorithm>
#include <cstring>
#include <set>
#include "driver/uart.h"
#include "esp_log.h"

#include "print_uart/print_uart.h"
#include "common_functions.h"
#include "serial_input_command.h"
#include "./custom/serial_input_command_define_help.h"
#include "config_var/config_var.h"
#include "wifi/wifi.h"
#include "./custom/config.h"


bool SerialInputCommand::splitArgumentByNameAndValue(const std::string& argument, std::string& configName, std::string& configValue)
{
    size_t separatorIndex = argument.find('=');
    if (separatorIndex == std::string::npos)
    {
        printUart("_EEE ERROR: falta símbolo igual");
        return false;
    }

    configName = argument.substr(0, separatorIndex);
    configValue = argument.substr(separatorIndex + 1);

    if (configName.empty())
    {
        printUart("_EEE ERROR: configName vacío");
        return false;
    }

    if (configValue.empty())
    {
        printUart("_EEE ERROR: configValue vacío");
        return false;
    }

    return true;
}


/**
 * @brief Extrae el argumento de un comando recibido por consola/UART, validando que el input comience por el comando esperado.
 *
 * Este método compara el inicio del string `input` con el comando `command`, ignorando mayúsculas/minúsculas.
 * Si el comando coincide, devuelve el fragmento restante como argumento, eliminando espacios en blanco al inicio y al final.
 * Si no coincide, o si el argumento está vacío, devuelve una cadena vacía y opcionalmente imprime un mensaje de error.
 *
 * Ejemplo:
 *   input:   "config setid 520=1"
 *   command: "config setid"
 *   retorno: "520=1"
 *
 * @param input           Cadena completa recibida (ej. desde UART).
 * @param command         Comando esperado (ej. "config setid").
 * @param print_required  Si es true, imprime mensajes de error cuando el comando no coincide o falta argumento.
 * @return std::string    Argumento extraído (sin espacios), o cadena vacía si no aplica.
 *
 * @note Este método no interpreta el contenido del argumento (ej. no separa clave=valor).
 *       Se recomienda validar delimitadores y contenido en una etapa posterior.
 */
std::string SerialInputCommand::_getArgument(const std::string& input, const std::string& command, bool print_required)
{
    // Verificar si el input empieza por el comando
    std::string inputUpper = input;
    std::transform(inputUpper.begin(), inputUpper.end(), inputUpper.begin(), ::toupper);
    std::string commandUpper = command;
    std::transform(commandUpper.begin(), commandUpper.end(), commandUpper.begin(), ::toupper);

    if (inputUpper.rfind(commandUpper, 0) != 0)
    {
        if (print_required)
        {
            printUart("No coincide el comando");
        }
        return "";
    }

    // Extraer lo que viene después del comando
    std::string rawArg = input.substr(command.length());

    // Trim del argumento
    trim(rawArg);
    // rawArg.erase(0, rawArg.find_first_not_of(" \t\r\n"));
    // rawArg.erase(rawArg.find_last_not_of(" \t\r\n") + 1);

    if (rawArg.empty() && print_required)
    {
        printUart("Falta argumento");
        return "";
    }

    return rawArg;
}


void SerialInputCommand::begin()
{
    initHelpEntries();
}


void SerialInputCommand::input()
{
    static std::string inputBuffer;
    static std::string inputCompleted;
    static std::string inputCompletedUpper;
    std::string argument;

    uint8_t data[SERIAL_INPUT_LINE_MAX_SIZE] = {0};
    uint16_t len = uart_read_bytes(UART_NUM_0, data, SERIAL_INPUT_LINE_MAX_SIZE - 1, 20 / portTICK_PERIOD_MS);

    if (len > 0)
    {
        for (uint16_t i = 0; i < len; ++i)
        {
            char c = static_cast<char>(data[i]);
            if (c == '\n' || c == '\r')
            {
                inputCompleted = inputBuffer;
                inputBuffer.clear();

                // Trim
                // auto trim = [](std::string& s)
                // {
                //     s.erase(0, s.find_first_not_of(" \t\r\n"));
                //     s.erase(s.find_last_not_of(" \t\r\n") + 1);
                // };
                trim(inputCompleted);

                if (inputCompleted.empty()) return;

                inputCompleted.erase(std::remove(inputCompleted.begin(), inputCompleted.end(), '\r'), inputCompleted.end());
                if (inputCompleted.length() > SERIAL_INPUT_LINE_MAX_SIZE)
                {
                    printUart("EEE La entrada excede los %d caracteres. Se descarta.", SERIAL_INPUT_LINE_MAX_SIZE);
                    return;
                }

                // Vacio
                if (inputCompleted == "") return;

                inputCompletedUpper = inputCompleted;
                std::transform(inputCompletedUpper.begin(), inputCompletedUpper.end(), inputCompletedUpper.begin(), ::toupper);

                if (inputCompletedUpper.rfind("HELP", 0) == 0 || inputCompletedUpper.rfind("INFO", 0) == 0 || inputCompletedUpper.rfind("AYUDA", 0) == 0)
                {
                    printUart("Comando de ayuda detectado.");
                    std::string filtro = _getArgument(inputCompletedUpper, "HELP");  // o "INFO"/"AYUDA" según el caso
                    _printHelp(filtro);
                    return;
                }

                printUart("");
                printUart("Ejecutando el comando: '%s'", inputCompleted.c_str());
                if (runInputCommand(inputCompleted))
                {
                    printUart("Fin del comando: '%s'", inputCompleted.c_str());
                    printUart("");
                }
                else
                {
                    printUart("EEE Comando no reconocido o error en la acción: '%s'. Escribe 'HELP' para ver los comandos disponibles.", inputCompleted.c_str());
                    printUart("");
                }
                return;
            }
            else if (c == 0x08 || c == 0x7F)  // Backspace o DEL
            {
                if (!inputBuffer.empty())
                    inputBuffer.pop_back();  // Elimina el último carácter
            }
            else
            {
                inputBuffer += c;
            }
        }
    }
}


void SerialInputCommand::_printHelp(const std::string coincidence)
{
    printUart("AYUDA/HELP/INFO:");

    std::string coincidenceUpper = coincidence;
    if (!coincidence.empty())
    {
        printUart("Filtro recibido: '%s'", coincidence.c_str());
        coincidenceUpper.erase(0, coincidenceUpper.find_first_not_of(" \t\n\r"));
        coincidenceUpper.erase(coincidenceUpper.find_last_not_of(" \t\n\r") + 1);
        std::transform(coincidenceUpper.begin(), coincidenceUpper.end(), coincidenceUpper.begin(), ::toupper);
    }

    std::string lastCategory = "";
    for (const auto& entry : helpEntries)
    {
        std::string commandUpper(entry.command);
        std::transform(commandUpper.begin(), commandUpper.end(), commandUpper.begin(), ::toupper);

        // Log de comparación
        if (!coincidenceUpper.empty())
        {
            if (commandUpper.find(coincidenceUpper) == std::string::npos) continue;
        }

        std::string category(entry.category);
        if (lastCategory != category)
        {
            printUart("\n================");
            printUart("%s", entry.category);
            printUart("================");
            lastCategory = category;
        }
   
        printUart("- %s", entry.command);
        printUart("      %s", entry.description);
    }
}
