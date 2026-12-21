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

#if CONFIG_COMPILE_WITH_NETWORK


#include "../ota_update.h"
#include "status_leds/custom/status_leds_define.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"


// El base llama con un valor alternante (pensado para parpadear). Además del LED
// OTA de la placa main, parpadean todos los LEDs de la placa interface (los que
// cuelgan del 595 del panel), para ver la descarga desde el panel.
void otaUpdateLedsDownloading(bool on)
{
    statusLeds().setDownloading(on);
    shiftbusPanelLedsBlink(on);
}

#endif
