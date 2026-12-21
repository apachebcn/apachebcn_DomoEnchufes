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


// Nº máximo de chips por cadena (165 de entrada o 595 de salida)
#define SHIFTBUS_MAX_CHIPS 4

// Nº máximo de cadenas 595 colgadas del mismo par CLOCK/LATCH
#define SHIFTBUS_MAX_CHAINS 2

// Semiperíodo del reloj en µs
#define SHIFTBUS_CLOCK_DELAY_US 5

// Intervalo de lectura de las entradas (botones) en ms. A 20 ms una pulsación
// corta se ve siempre (con 100 ms se perdían los toques rápidos).
#define SHIFTBUS_READ_INTERVAL_MS 20

// Antirrebote: nº de lecturas consecutivas iguales para aceptar un cambio
// (3 × 20 ms = 60 ms de confirmación: suficiente contra el rebote de los
// pulsadores y sin que haya que mantener pulsado)
#define SHIFTBUS_DEBOUNCE_SAMPLES 3

// Retardo (ms) tras apagar un relé antes de poder volver a encenderlo.
// Evita el chattering si se pulsa muchas veces seguidas (web o pulsador físico):
// SOLO se bloquea el reencendido; apagar siempre es inmediato. Cada relé tiene
// su propio contador (no bloquea los demás enchufes).
#define SHIFTBUS_MIN_SWITCH_MS 1000

// Trazas del bus: en tiempo de ejecución, con el nivel DEBUG de los botones
// (CFG_LOG_LEVEL_BTN1..BTN13). Tag de log: "SHIFTBUS" (ver print_uart/custom/levels.h).
