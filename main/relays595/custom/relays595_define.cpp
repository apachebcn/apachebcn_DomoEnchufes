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

#include "./relays595_define.h"
#include "../relays595.h"


static_assert(RL595_CHIP_COUNT >= 1 && RL595_CHIP_COUNT <= SHIFT595_MAX_CHIPS,
              "RL595_CHIP_COUNT fuera del rango soportado por SHIFT595_MAX_CHIPS");

static const Relays595Config driverConfig =
{
    RL595_CHIP_COUNT,   // chipCount
    RL595_PIN_LATCH,    // pinLatch
    RL595_PIN_CLOCK,    // pinClock
    RL595_PIN_DATA,     // pinData
    RL595_PIN_ENABLE    // pinEnable
};


const Relays595Config& relays595GetConfig()
{
    return driverConfig;
}
