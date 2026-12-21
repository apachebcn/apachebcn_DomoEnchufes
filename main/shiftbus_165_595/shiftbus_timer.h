/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Timer periódico que lee el bus (165 + restauración de las salidas 595).
 */
#include "CONFIG.h"
#pragma once


// Crea y arranca el timer de lectura del bus
void initShiftBusTimer();
void stopShiftBusTimer();
