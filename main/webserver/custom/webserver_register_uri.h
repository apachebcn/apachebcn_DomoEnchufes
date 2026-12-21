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

void register_uri(httpd_handle_t server, const httpd_uri_t* uri);
void register_uris(httpd_handle_t server);

// HTML PAGES   

#include "http_server/html_pages/home/html_page.h"
#include "http_server/html_pages/config_buttons/html_page.h"
#include "http_server/html_pages/config_network/html_page.h"
#include "http_server/html_pages/config_info/html_page.h"
#include "http_server/html_pages/config_security/html_page.h"
#include "http_server/html_pages/config_test/html_page.h"
#include "http_server/html_pages/config_test_main/html_page.h"
#include "http_server/html_pages/config_test_interface/html_page.h"
#include "http_server/html_pages/config_debug/html_page.h"
#include "http_server/html_pages/config_firmware/html_page.h"
#include "http_server/html_pages/config_firmware_downloading/html_page.h"
#include "http_server/html_pages/login/html_page.h"


// HTML ACTIONS

#include "http_server/webserver_api/html_page.h"
#include "http_server/api/api.h"


#endif  // CONFIG_COMPILE_WITH_NETWORK
