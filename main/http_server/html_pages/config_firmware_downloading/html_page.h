/**
 * @file        main.cpp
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

extern httpd_uri_t config_firmware_downloading_get_uri;
extern httpd_uri_t config_firmware_downloading_post_uri;

#endif  // CONFIG_COMPILE_WITH_NETWORK