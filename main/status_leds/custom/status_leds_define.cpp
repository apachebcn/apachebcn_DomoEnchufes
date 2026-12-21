/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "./status_leds_define.h"
#include "../status_leds.h"


static StatusLedsClass s_statusLeds;

static const StatusLedsConfig s_config =
{
    SL_PIN_POWER,
    SL_PIN_WIFI,
    SL_PIN_OTA
};


StatusLedsClass& statusLeds()
{
    return s_statusLeds;
}


const StatusLedsConfig& statusLedsGetConfig()
{
    return s_config;
}


void statusLedsSetup()
{
    s_statusLeds.setup(statusLedsGetConfig());
}
