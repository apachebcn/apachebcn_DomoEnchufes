/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#pragma once


// Nº máximo de chips 595 soportados por el módulo (ampliar si el proyecto necesita más)
#define SHIFT595_MAX_CHIPS 4

// Semiperíodo del reloj de los chips 595 en µs
#define SHIFT595_CLOCK_DELAY_US 5

// Trazas del driver: en tiempo de ejecución, con el nivel DEBUG de los botones
// (CFG_LOG_LEVEL_BTN1..BTN13). Tag de log: "RELAYS" (ver print_uart/custom/levels.h).

// Autotest de la cadena 595 al arrancar: alterna 0x5555 / 0xAAAA y no arranca el resto
#define RL595_SELFTEST 0
#define RL595_SELFTEST_PERIOD_MS 2000
