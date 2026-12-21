/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * El módulo base ota_update.cpp (compartido con otros proyectos, no se modifica)
 * hace '#include "leds/leds.h"'. En este proyecto los LEDs viven en el módulo
 * status_leds, así que esta cabecera solo existe para que compile ese include;
 * el gancho de la descarga OTA (otaUpdateLedsDownloading) se declara en
 * ota_update/custom/ota_update_define.h.
 */
#include "CONFIG.h"
#pragma once
