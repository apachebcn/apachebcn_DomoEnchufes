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


// Máximo número de manejadores de URI en el servidor HTTP
#define CONFIG_HTTPD_MAX_URI_HANDLERS 40


// Definición del tamaño máximo permitido para los datos POST recibidos
// (la página /config_buttons envía 12 botones x 9 variables ≈ 2,2 KB)
#define MAX_POST_SIZE 4096
