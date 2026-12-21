/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"


#pragma once


#if CONFIG_COMPILE_WITH_NETWORK == 1

extern httpd_uri_t config_test_interface_uri;
extern httpd_uri_t config_test_interface_post_uri;

#endif  // CONFIG_COMPILE_WITH_NETWORK
