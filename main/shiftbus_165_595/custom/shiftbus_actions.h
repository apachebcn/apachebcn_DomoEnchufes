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
 * Acciones a ejecutar con cada evento de los botones del bus (lo implementa el proyecto).
 */
#include "CONFIG.h"
#pragma once

#include <string>


class ShiftButtonClass;

// Conmuta el enchufe asociado al botón respetando el tiempo mínimo entre
// conmutaciones (anti-chattering). Devuelve true si el estado cambió.
bool shiftbusTogglePlug(ShiftButtonClass* button, const char* origin);

// Fija el estado de un enchufe respetando el anti-chattering al encender.
bool shiftbusSetPlug(ShiftButtonClass* button, bool on, const char* origin);

// Función de la pulsación larga: enciende los enchufes marcados en
// CFG_BUTTONn_LONG_PRESS_PROPAGATE (12 bits, uno por botón). Devuelve true si
// encendió alguno.
bool shiftbusLongPressPlug(ShiftButtonClass* button, const char* origin);

void button_pressed_action(std::string buttonName);
void button_short_closed_action(std::string buttonName);
void button_short_opened_action(std::string buttonName);
void button_long_closed_action(std::string buttonName);
void button_long_opened_action(std::string buttonName);
