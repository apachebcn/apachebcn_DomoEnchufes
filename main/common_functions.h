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
#include "esp_http_server.h"

void printTask(TaskHandle_t task, UBaseType_t stack_size_words);
void printTasks();
void trim(std::string& s);
bool isSafeString(const char* ptr);
std::string replaceChar(const std::string& input, char toReplace, const std::string& replacement);
bool isNumeric(const std::string& value);

#if CONFIG_COMPILE_WITH_NETWORK == 1
    std::string urlDecode(const std::string &src);
    std::string urlEncode(const std::string &src);
    void urlFilter(std::string& url);
#endif
