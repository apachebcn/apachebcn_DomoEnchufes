/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-03-12
 * @license     MIT License
 *
 * @details
 * Supervisa de forma periodica el estado de WiFi y fuerza reconexion si detecta
 * estados inconsistentes (sin enlace real aunque no haya evento de desconexion).
 */
#include "CONFIG.h"
#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1
void taskWifiAlive(void* pvParameters);
#endif  // CONFIG_COMPILE_WITH_NETWORK == 1
