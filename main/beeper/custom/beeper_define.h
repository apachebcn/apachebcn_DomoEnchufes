/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-20
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * DEFINICIONES DEL PROYECTO:
 *  - Zumbador pasivo en GPIO12, PWM por LEDC
 */
#include "CONFIG.h"
#pragma once

#include <cstdint>

#include "../beeper.h"


// GPIO12 es pin de strapping (MTDI): el zumbador no debe tirar de él a nivel alto en el arranque
#define BEEP_PIN           12
#define BEEP_FREQ_HZ       2500
#define BEEP_BUTTON_MS     40
#define BEEP_DOUBLE_GAP_MS 60
#define BEEP_BOOT_MS       30
#define BEEP_BOOT_GAP_MS   30
#define BEEP_BOOT_BEEPS    7


const BeeperConfig& beeperGetConfig();

BeeperClass& beeper();

void beeperSetup();

void beeperBeep(uint16_t freqHz, uint16_t durationMs);

// Dos tonos separados BEEP_DOUBLE_GAP_MS (no bloquea)
void beeperDoubleBeep(uint16_t freqHz, uint16_t durationMs);

// Efecto de arranque: secuencia de pitidos
void beeperStartupEffect();
