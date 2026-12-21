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
 * Autotest de la cadena de 595: envía patrones intercalados para poder medir
 * cada salida con el tester sin depender del resto del firmware.
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>


// Bucle infinito: alterna 0x5555 / 0xAAAA cada RL595_SELFTEST_PERIOD_MS
void relays595SelfTest();

// Recorrido bloqueante de las salidas: RELAY1..RELAYn uno a uno, luego todos
// encendidos y todos apagados. Pensado para probar la cadena con LEDs en banco
// (comandos 'TEST RELAYS' y botón de la web).
void relays595TestWalk(uint16_t stepMs);
