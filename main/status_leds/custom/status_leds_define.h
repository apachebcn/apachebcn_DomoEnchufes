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
 * DEFINICIONES DEL PROYECTO (lo único a tocar al reutilizar el módulo):
 *  - LEDs de estado cableados directos a GPIO: alimentación, WiFi y OTA
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>

#include "../status_leds.h"


// ===================== Conexionado de los LEDs de estado =====================
// Cada LED va de GPIO -> resistencia 250 Ω -> LED -> GND, así que se enciende
// con el GPIO a nivel alto (sin inversión).
// ⚠️ Estos GPIO no pueden coincidir con los del panel (26/27/33/25) ni con los
//     del 595 de relés (23/22/21/19) ni con UART0 (1/3).
#define SL_PIN_POWER    18  // RDON1 -> DON1: alimentación (siempre encendido)
#define SL_PIN_WIFI     17  // RDMAINWIFI1 -> DMAINWIFI1: testigo del WiFi
#define SL_PIN_OTA      16  // RLEDOTA1 -> DOTA1: testigo de la descarga OTA


// Conexionado que usará el driver de LEDs de estado
const StatusLedsConfig& statusLedsGetConfig();

// LEDs de estado del proyecto
StatusLedsClass& statusLeds();

// Configura los GPIO (LED de alimentación encendido)
void statusLedsSetup();
