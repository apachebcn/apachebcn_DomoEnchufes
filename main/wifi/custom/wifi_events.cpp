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


#if CONFIG_COMPILE_WITH_NETWORK == 1


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

#include "print_uart/print_uart.h"
#include "webserver/webserver.h"
#include "config_var/config_var.h"
#include "wifi/custom/wifi_events.h"
#include "wifi/wifi.h"
#include "ntp/ntp.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "status_leds/custom/status_leds_define.h"

void wifiSetLed(uint8_t state)
{
    ShiftLedsClass& leds = panelLeds();

    switch(state)
    {
        case WIFI_STATE_DISCONNECTED:
            leds.set(SB_PANEL_LED_WIFI, false);
            statusLeds().setWifi(false);
            break;
        case WIFI_STATE_CONNECTED:
            leds.set(SB_PANEL_LED_WIFI, true);
            statusLeds().setWifi(true);
            break;
        case WIFI_STATE_CONNECTING:
            leds.set(SB_PANEL_LED_WIFI, false);
            statusLeds().setWifi(false);
            break;
        default:
            break;
    }
}


void hookWifiChangeToConnected()
{
    // NTP: arrancar la sincronización limitada de hora (5 intentos de 60 s)
    Ntp.startSyncTask();

    if (!Webserver.isActive()) 
    {
        printUartI(LOG_TAG, "Lanzando servidor web");
        xTaskCreate([](void*)
        {
            vTaskDelay(pdMS_TO_TICKS(500)); // espera real
            Webserver.start();
            vTaskDelete(NULL);
        }, "webserver_delayed_start", 4096, NULL, 5, NULL);
    }
    wifiSetLed(WIFI_STATE_CONNECTED);
}


void hookWifiChangeToUnconnected()
{
    xTaskCreate([](void*)
    {
        Webserver.end();
        vTaskDelete(NULL);
    }, "webserver_delayed_stop", 3072, NULL, 5, NULL);
    wifiSetLed(WIFI_STATE_DISCONNECTED);
}


void hookWifiConnecting()
{
    wifiSetLed(WIFI_STATE_CONNECTING);
}


#endif // CONFIG_COMPILE_WITH_NETWORK == 1
