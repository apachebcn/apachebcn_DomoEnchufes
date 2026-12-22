/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-12-22
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "print_uart/print_uart.h"
#include "config_var/config_var.h"
#include "status_leds/custom/status_leds_define.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "./status_leds_selftest.h"


void ledsTestWalk(uint16_t durationMs)
{
    const bool interfaceEnabled = ConfigVar::getValueBoolByName("CFG_INTERFACE_ENABLE");

    printUart("\n\r##################################################################\n\r");
    printUart(" TEST LEDS: placa principal%s\n\r",
              interfaceEnabled ? " + placa interface" : "");
    printUart("##################################################################\n\r");

    statusLeds().test(durationMs);

    if (!interfaceEnabled)
    {
        printUart("TEST LEDS -> placa interface desactivada (CFG_INTERFACE_ENABLE = 0), se omite\n\r");
        return;
    }

    if (!panelLeds().isReady())
    {
        printUart("⚠️ TEST LEDS -> placa interface activada pero el bus del panel no está listo, se omite\n\r");
        return;
    }

    panelLeds().test(durationMs);
}
