/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Cabecera para la clase WifiNetwork, parte del proyecto 'Termostato diferencial' basado en ESP32 con ESP-IDF.
 * Declaración de la API pública y miembros internos.
 */
#pragma once


#if CONFIG_COMPILE_WITH_NETWORK == 1


#include <string>
#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/semphr.h"

#define WIFI_STATE_DISCONNECTED 0
#define WIFI_STATE_CONNECTING 1
#define WIFI_STATE_CONNECTED 2

#define WIFI_CONNECTED_BIT BIT0
#define WIFI_FAIL_BIT      BIT1


class WifiNetwork
{

    public:

        WifiNetwork();

        uint8_t getState();
        void reconnectNotAlive();
        std::string getStrIp();
        std::string getStrInfo();
        void printInfo(bool directUartPrint = false);

        void connect();
        void disconnect();

        std::string getStrScan();
        void scan(bool directUartPrint = false);

        // Eventos
        static void event_handler_thunk(
            void* arg,
            esp_event_base_t event_base,
            int32_t event_id,
            void* event_data
        );

        esp_netif_t* getNetif() const { return netif; }

    private:

        void event_handler(
            esp_event_base_t event_base,
            int32_t event_id,
            void* event_data
        );

        // Intenta conectar y marca el estado CONNECTING con su tick para que
        // el watchdog de reconnectNotAlive() pueda detectar un atasco.
        bool reconnectAttempt();

        EventGroupHandle_t wifi_event_group;
        bool enabled;
        bool initialized;

        bool netif_initialized;
        bool event_loop_initialized;
        esp_netif_t* netif;

        esp_event_handler_instance_t wifi_event_instance;
        esp_event_handler_instance_t ip_event_instance;

        static constexpr TickType_t WIFI_CONNECT_TIMEOUT = pdMS_TO_TICKS(10000);
        static constexpr uint32_t WIFI_CONNECTING_WATCHDOG_MS = 15000;

        typedef enum
        {
            _WIFI_STATE_DISCONNECTED,
            _WIFI_STATE_CONNECTING,
            _WIFI_STATE_CONNECTED
        } wifi_state_t;

        wifi_state_t wifi_state;

        // Tick en el que se produjo el último cambio de estado. Permite
        // detectar si el driver se queda "colgado" en CONNECTING.
        TickType_t state_change_tick;

        SemaphoreHandle_t wifiReconnectSemaphore;
};

extern WifiNetwork Wifi;

#endif  // CONFIG_COMPILE_WITH_NETWORK
