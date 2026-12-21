/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-03-12
 * @license     MIT License
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "tasks/task_wifi_alive.h"
#include "wifi/wifi.h"

void taskWifiAlive(void* pvParameters)
{
    (void)pvParameters;

    while (true)
    {
        ulTaskNotifyTake(pdTRUE, pdMS_TO_TICKS(20000));
        Wifi.reconnectNotAlive();
    }
}

#endif  // CONFIG_COMPILE_WITH_NETWORK == 1
