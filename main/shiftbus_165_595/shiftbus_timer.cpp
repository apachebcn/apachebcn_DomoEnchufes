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

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#include "print_uart/print_uart.h"
#include "print_uart/custom/levels.h"
#include "shiftbus.h"
#include "shiftbus_timer.h"
#include "./custom/config.h"
#include "./custom/shiftbus_define.h"


static TimerHandle_t s_busTimer = nullptr;


static void busTimerCallback(TimerHandle_t xTimer)
{
    // Descarga OTA en curso: no se leen los 165. Escribir la flash descoloca el
    // bus y las lecturas dan pulsaciones fantasma (los relés conmutan solos).
    // Los LEDs los lleva el parpadeo y, al acabar, el volcado de más abajo los
    // devuelve al estado de los relés.
    if (!shiftbusOtaDownloadActive())
    {
        // Lee los 165, actualiza los botones y reenvía el estado de las cadenas 595
        shiftbusPanel().readInputs();
    }

    // Los LEDs del panel siguen siempre a los relés: si algo los deja atrás
    // (reconfiguración, glitch...) se corrigen aquí.
    shiftbusSyncPlugsWithRelays(false);
}


void initShiftBusTimer()
{
    // Se puede llamar varias veces (p.ej. al reactivar la placa interface): si el
    // timer ya existe solo hay que volver a arrancarlo.
    if (s_busTimer == nullptr)
    {
        s_busTimer = xTimerCreate(
            "ShiftBusTimer",
            pdMS_TO_TICKS(SHIFTBUS_READ_INTERVAL_MS),
            pdTRUE,
            (void*)0,
            busTimerCallback
        );

        if (s_busTimer == nullptr)
        {
            printUartE(LOG_TAG_BUTTONS, "error al crear el timer del bus");
            return;
        }

        printUartI(LOG_TAG_BUTTONS, "timer del bus creado");
    }

    if (xTimerStart(s_busTimer, 0) != pdPASS)
    {
        printUartE(LOG_TAG_BUTTONS, "error al arrancar el timer del bus");
    }
}


void stopShiftBusTimer()
{
    if (s_busTimer != nullptr)
    {
        xTimerStop(s_busTimer, 0);
        vTimerSetTimerID(s_busTimer, nullptr);
    }
}
