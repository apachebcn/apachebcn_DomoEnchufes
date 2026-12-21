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

#if CONFIG_COMPILE_WITH_NETWORK == 1
#include <map>
#include <string>
#include <esp_http_server.h>

#include "print_uart/print_uart.h"

std::string webserver_action_scan_wifi();
bool add_html_action(const std::string& name, std::string& html_response, httpd_req_t* req);

#endif // CONFIG_COMPILE_WITH_NETWORK
