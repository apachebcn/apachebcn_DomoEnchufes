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
 * DEFINICIONES DEL PROYECTO (lo único a tocar al reutilizar el módulo):
 *  - Conexionado de los chips 595 (salidas)
 */
#include "CONFIG.h"
#pragma once

#include "../relays595.h"


// ===================== Conexionado de los chips 595 =====================
// Alimentación 3V3. Cadena: URELAYS1 pin 9 (QH') -> URELAYS2 pin 14 (SER);
// URELAYS2 pin 9 (QH') sin conectar. /SRCLR (pin 10) de ambos a 3V3.
// Bus PROPIO: ni CLOCK ni LATCH se comparten con el panel (165 + 595 del módulo shiftbus).
// ⚠️ El /OE solo existe en esta placa. Durante el reset el GPIO queda como entrada flotante,
//    así que pon un pull-up externo de 10k a 3V3: los relés arrancan deshabilitados.
#define RL595_PIN_LATCH     23      // RCLK_RELAYS -> pin 12 (RCLK) de los dos chips
#define RL595_PIN_CLOCK     22      // CLK_RELAYS -> pin 11 (SRCLK) de los dos chips
#define RL595_PIN_DATA      21      // MAIN_DATA_RELAYS -> pin 14 (SER) de URELAYS1
#define RL595_PIN_ENABLE    19      // MAIN_DATA_RELAYS_OE -> pin 13 (/OE), activo a nivel bajo

#define RL595_CHIP_COUNT    2       // 2 chips 595 -> 16 salidas (se usan 12 relés)
#define RL595_RELAY_COUNT   12      // RELAY1..RELAY12

// chip 0 = URELAYS1, chip 1 = URELAYS2; bit 0 = QA ... bit 7 = QH.
// Con setWord(): bit 0 = RELAY1, bit 1 = RELAY2 ... bit 11 = RELAY12.

// Mapa relé lógico (índice 0 = RELAY1) -> salida física {chip, bit}
// El PCB main no sigue el orden QA..QH:
//   URELAYS1: QA -> P8 (RELAY8), QB -> P1 (RELAY1) ... QH -> P7 (RELAY7)
//   URELAYS2: QA sin conectar, QB -> P9 (RELAY9) ... QE -> P12 (RELAY12)
#define RL595_RELAY_OUTPUT_TABLE \
    {0, 1}, /* RELAY1  -> URELAYS1 QB */ \
    {0, 2}, /* RELAY2  -> URELAYS1 QC */ \
    {0, 3}, /* RELAY3  -> URELAYS1 QD */ \
    {0, 4}, /* RELAY4  -> URELAYS1 QE */ \
    {0, 5}, /* RELAY5  -> URELAYS1 QF */ \
    {0, 6}, /* RELAY6  -> URELAYS1 QG */ \
    {0, 7}, /* RELAY7  -> URELAYS1 QH */ \
    {0, 0}, /* RELAY8  -> URELAYS1 QA */ \
    {1, 1}, /* RELAY9  -> URELAYS2 QB */ \
    {1, 2}, /* RELAY10 -> URELAYS2 QC */ \
    {1, 3}, /* RELAY11 -> URELAYS2 QD */ \
    {1, 4}  /* RELAY12 -> URELAYS2 QE */

// Conexionado que usará el driver de chips 595
const Relays595Config& relays595GetConfig();
