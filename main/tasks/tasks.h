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
#pragma once


#include "freertos/FreeRTOS.h"
#include "freertos/task.h"


// Tamaño de las pilas de las tareas en palabras (4 bytes por palabra)
#define TASK_SERIAL_INPUT_COMMAND_SIZE 1024*3
#define TASK_LAZY_ACTIONS_SIZE 1024*5
#if CONFIG_COMPILE_WITH_NETWORK
    #define TASK_WIFI_ALIVE_SIZE 1024*3
#endif



extern TaskHandle_t handleTaskSerialInputCommand;
extern TaskHandle_t handleTaskLazyActions;
#if CONFIG_COMPILE_WITH_NETWORK
    extern TaskHandle_t handleTaskWifiAlive;
#endif

void loadTasks();
