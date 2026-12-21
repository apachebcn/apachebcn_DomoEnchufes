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
 * Estado de hardware para la página de test (/config_test): botones, LEDs del
 * panel, LEDs de estado y el nivel/voltaje de cada pata de cada chip.
 */
#include "CONFIG.h"
#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <string>


namespace HardwareView
{
    // JSON con el estado completo: botones, LEDs, chips 165 (entradas) y
    // chips 595 (LEDs del panel y relés), con nivel lógico y voltaje por pata.
    std::string toJson();
}

#endif // CONFIG_COMPILE_WITH_NETWORK
