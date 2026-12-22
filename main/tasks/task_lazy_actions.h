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
#pragma once


void taskLazyActions(void* pvParameters);

void cue_lazy_action_reboot(const char* function_name);
#if CONFIG_COMPILE_WITH_NETWORK == 1
    void cue_lazy_action_ota_update(const char* function_name);
#endif
void cue_lazy_action_config_clear(const char* function_name);
void cue_lazy_action_config_clear_no_network(const char* function_name);
void cue_lazy_action_test_leds(const char* function_name);
void cue_lazy_action_test_relays(const char* function_name);
