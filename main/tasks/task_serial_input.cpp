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


#include "serial_input_command/serial_input_command.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "print_uart/print_uart.h"
#include "tasks/task_serial_input.h"
#include "tasks/tasks.h"

void taskSerialInputCommand(void* pvParameters)
{
    TaskHandle_t handle = xTaskGetCurrentTaskHandle();
    const char* taskName = pcTaskGetName(handle);  // También puedes usar esta variante
    printUart("✅ Tarea %s creada para el Núcleo %d\n\r", taskName, xPortGetCoreID());
    while (true)
    {
        vTaskDelay(pdMS_TO_TICKS(500));
        SerialInputCommand::input();
    }
}
