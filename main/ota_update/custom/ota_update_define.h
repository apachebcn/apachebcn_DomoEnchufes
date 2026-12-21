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

// Gancho que llama el módulo base (ota_update.cpp) en cada 1 % de descarga.
// El base alterna el valor (true/false) porque está pensado para parpadear;
// en este proyecto no hay parpadeo: el LED OTA se enciende durante la descarga.
void otaUpdateLedsDownloading(bool on);

#endif

