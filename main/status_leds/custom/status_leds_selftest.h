/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-22
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Test visual de LEDs: placa principal (POWER/WIFI/OTA) y placa interface
 * (LED 1..13 del 595) si CFG_INTERFACE_ENABLE está activada.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>


// Todos los LEDs encendidos durante durationMs y después apagados.
// La placa interface solo se toca si CFG_INTERFACE_ENABLE está activada.
void ledsTestWalk(uint16_t durationMs);
