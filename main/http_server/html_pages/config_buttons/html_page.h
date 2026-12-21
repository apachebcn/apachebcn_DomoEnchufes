/**
 * @file        html_page.h
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"


#pragma once


#if CONFIG_COMPILE_WITH_NETWORK == 1

extern httpd_uri_t config_buttons_get_uri;
extern httpd_uri_t config_buttons_post_uri;

#endif  // CONFIG_COMPILE_WITH_NETWORK
