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


#include "./tasks.h"
#include "./tasks/task_serial_input.h"
#include "./tasks/task_lazy_actions.h"
#if CONFIG_COMPILE_WITH_NETWORK
    #include "./tasks/task_wifi_alive.h"
#endif
#include "common_functions.h"


TaskHandle_t handleTaskSerialInputCommand = nullptr;
TaskHandle_t handleTaskLazyActions = nullptr;
#if CONFIG_COMPILE_WITH_NETWORK
    TaskHandle_t handleTaskWifiAlive = nullptr;
#endif


void loadTasks()
{

    // Task for serial input loop
    xTaskCreatePinnedToCore(
        taskSerialInputCommand,                     // 🧠 Función que se ejecutará en bucle
        "SerialInputCommandLoop",                   // 🏷️ Nombre de la tarea (para depuración)
        TASK_SERIAL_INPUT_COMMAND_SIZE,             // 📦 Tamaño de la pila en palabras (cada palabra = 4 bytes)
        NULL,                                       // 🎒 Parámetro que se le pasa a la tarea (en este caso, nada)
        2,                                          // ⚖️ Prioridad de la tarea (cuanto más alto, más prioridad)
        &handleTaskSerialInputCommand,              // 📍 Puntero para guardar el handle de la tarea (no lo usamos aquí)
        0                                           // 🖥️ Núcleo donde se ejecutará la tarea
    );
    // printTask(handleTaskSerialInputCommand, TASK_SERIAL_INPUT_COMMAND_SIZE);


    xTaskCreatePinnedToCore(
        taskLazyActions,                            // 🧠 Función que se ejecutará en bucle
        "TLazyActions",                             // 🏷️ Nombre de la tarea (para depuración)
        TASK_LAZY_ACTIONS_SIZE,                     // 📦 Tamaño de la pila en palabras (cada palabra = 4 bytes)
        NULL,                                       // 🎒 Parámetro que se le pasa a la tarea (en este caso, nada)
        4,                                          // ⚖️ Prioridad de la tarea (cuanto más alto, más prioridad)
        &handleTaskLazyActions,                     // 📍 Puntero para guardar el handle de la tarea (no lo usamos aquí)
        1                                           // 🖥️ Núcleo donde se ejecutará la tarea
    );
    // printTask(handleTaskLazyActions, TASK_LAZY_ACTIONS_SIZE);


    #if CONFIG_COMPILE_WITH_NETWORK

        xTaskCreatePinnedToCore(
            taskWifiAlive,
            "TWifiAlive",
            TASK_WIFI_ALIVE_SIZE,
            NULL,
            3,
            &handleTaskWifiAlive,
            0
        );
    #endif
}