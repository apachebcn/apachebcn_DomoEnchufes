/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "print_uart/print_uart.h"
#include "tasks/tasks.h"
#include "./task_lazy_actions.h"
#include "config_var/config_var.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "relays595/relays595.h"
#include "relays595/custom/relays595_selftest.h"
#include "status_leds/custom/status_leds_selftest.h"
#include "ota_update/ota_update.h"
#include "webserver/webserver.h"


// Variables para acciones diferidas

volatile bool lazy_action_reboot = false;
void cue_lazy_action_reboot(const char* function_name)
{
    lazy_action_reboot = true;
    printUart("Acción diferida: REBOOT solicitada desde '%s'", function_name);
}

volatile bool lazy_action_config_clear = false;
void cue_lazy_action_config_clear(const char* function_name)
{
    lazy_action_config_clear = true;
    printUart("Acción diferida: CONFIG CLEAR solicitada desde '%s'", function_name);
}

volatile bool lazy_action_config_clear_no_network = false;
void cue_lazy_action_config_clear_no_network(const char* function_name)
{
    lazy_action_config_clear_no_network = true;
    printUart("Acción diferida: CONFIG CLEAR WITH NO NETWORK solicitada desde '%s'", function_name);
}

volatile bool lazy_action_test_relays = false;
void cue_lazy_action_test_relays(const char* function_name)
{
    lazy_action_test_relays = true;
    printUart("Acción diferida: TEST RELAYS solicitada desde '%s'", function_name);
}

volatile bool lazy_action_test_leds = false;
void cue_lazy_action_test_leds(const char* function_name)
{
    lazy_action_test_leds = true;
    printUart("Acción diferida: TEST LEDS solicitada desde '%s'", function_name);
}

#if CONFIG_COMPILE_WITH_NETWORK == 1
    volatile bool lazy_action_ota_update = false;
    void cue_lazy_action_ota_update(const char* function_name)
    {
        lazy_action_ota_update = true;
        printUart("Acción diferida: OTA UPDATE solicitada desde '%s'", function_name);
    }
#endif


void taskLazyActions(void* pvParameters)
{
    TaskHandle_t handle = xTaskGetCurrentTaskHandle();
    const char* taskName = pcTaskGetName(handle);  // También puedes usar esta variante
    printUart("✅ Tarea %s creada para el Núcleo %d\n\r", taskName, xPortGetCoreID());
    while (true)
    {
        if (lazy_action_reboot)
        {
            lazy_action_reboot = false;
            printUart("RUN lazy_action_reboot");
            esp_restart();
        }
        if (lazy_action_config_clear)
        {
            lazy_action_config_clear = false;
            printUart("RUN lazy_action_config_clear");
            ConfigVar::Reset();
        }
        if (lazy_action_config_clear_no_network)
        {
            lazy_action_config_clear_no_network = false;
            printUart("RUN lazy_action_config_clear_no_network");
            ConfigVar::ResetKeepingNetworkValues();
        }
        if (lazy_action_test_leds)
        {
            lazy_action_test_leds = false;
            printUart("RUN lazy_action_test_leds");
            ledsTestWalk(2000);
        }
        if (lazy_action_test_relays)
        {
            lazy_action_test_relays = false;
            printUart("RUN lazy_action_test_relays");
            relays595TestWalk(500);
        }
        #if CONFIG_COMPILE_WITH_NETWORK == 1
            if (lazy_action_ota_update)
            {
                lazy_action_ota_update = false;
                printUart("RUN lazy_action_ota_update");
                // Relés a OFF e inhibidos antes de tocar la flash: tras el reinicio
                // también quedarán apagados, así que se apagan ya y no pueden
                // conmutar mientras dura la descarga.
                shiftbusAllOff();
                Relays595.setInhibited(true);
                // Desde aquí y hasta que termine no se leen los 165: con la flash
                // ocupada dan pulsaciones fantasma y los relés conmutan solos.
                shiftbusOtaDownloadStart();
                OtaUpdate::update();
                // Si la descarga acaba bien no se llega aquí (el equipo reinicia)
                shiftbusOtaDownloadEnd();
                Relays595.setInhibited(ConfigVar::getValueBoolByName("CFG_INHIBITE_RELAYS"));
            }
        #endif // CONFIG_COMPILE_WITH_NETWORK
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}
