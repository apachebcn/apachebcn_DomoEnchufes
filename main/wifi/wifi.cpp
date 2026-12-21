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

#include <string>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <regex>
#include <sstream>
#include <iomanip>

#include "esp_err.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_netif.h"
#include "freertos/event_groups.h"
#include "lwip/ip_addr.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h" // usar bundle de certificados

#include "print_uart/print_uart.h"
#include "wifi.h"
#include "./custom/wifi_config_vars.h"
#include "./custom/wifi_events.h"


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

WifiNetwork Wifi;

static void fillStaConfig(wifi_config_t* wifi_config, const std::string& ssid, const std::string& pass)
{
    memset(wifi_config, 0, sizeof(*wifi_config));
    strlcpy((char*)wifi_config->sta.ssid, ssid.c_str(), sizeof(wifi_config->sta.ssid));
    strlcpy((char*)wifi_config->sta.password, pass.c_str(), sizeof(wifi_config->sta.password));

    // Acelera la asociación inicial evitando escaneo completo cuando el AP objetivo está visible.
    wifi_config->sta.scan_method = WIFI_FAST_SCAN;
    wifi_config->sta.sort_method = WIFI_CONNECT_AP_BY_SIGNAL;
    wifi_config->sta.threshold.rssi = -127;
    wifi_config->sta.threshold.authmode = WIFI_AUTH_OPEN;
    wifi_config->sta.pmf_cfg.capable = true;
    wifi_config->sta.pmf_cfg.required = false;
}

// Argumentos para la tarea de reconexión con backoff.
struct WifiBackoffArgs
{
    WifiNetwork* self;
    bool* pending;
};


// Un gateway fuera de la subred deja al ESP32 sin ruta a Internet: ni DNS, ni NTP, ni OTA.
static bool isGatewayInSubnet(const std::string& ipStr, const std::string& maskStr, const std::string& gwStr)
{
    const uint32_t ip   = ipaddr_addr(ipStr.c_str());
    const uint32_t mask = ipaddr_addr(maskStr.c_str());
    const uint32_t gw   = ipaddr_addr(gwStr.c_str());

    if (ip == IPADDR_NONE || mask == IPADDR_NONE || gw == IPADDR_NONE)
    {
        return false;
    }

    return (ip & mask) == (gw & mask);
}


// Con DHCP el DNS del router queda como principal y el de config como respaldo:
// si el principal no responde, lwIP reintenta con el siguiente servidor.
static void applyConfigDnsBackup(esp_netif_t* netif)
{
    if (getConfigWifiDinamicEnable())
    {
        return;   // con IP estática ya se configuró como DNS principal
    }

    const std::string dnsStr = getConfigWifiDinamicDns();
    const uint32_t dnsAddr = ipaddr_addr(dnsStr.c_str());
    if (netif == nullptr || dnsAddr == 0 || dnsAddr == IPADDR_NONE)
    {
        return;
    }

    esp_netif_dns_info_t dns_info = {};
    dns_info.ip.u_addr.ip4.addr = dnsAddr;
    dns_info.ip.type = IPADDR_TYPE_V4;

    if (esp_netif_set_dns_info(netif, ESP_NETIF_DNS_BACKUP, &dns_info) == ESP_OK)
    {
        printUartI(LOG_TAG, "🔎 DNS de respaldo (CFG_NETWORK_DINAMIC_DNS): %s", dnsStr.c_str());
    }
    else
    {
        printUartW(LOG_TAG, "No se pudo aplicar el DNS de respaldo '%s'", dnsStr.c_str());
    }
}


bool WifiNetwork::reconnectAttempt()
{
    esp_err_t err = esp_wifi_connect();
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "esp_wifi_connect() falló: %s", esp_err_to_name(err));
        wifi_state = _WIFI_STATE_DISCONNECTED;
        state_change_tick = xTaskGetTickCount();
        return false;
    }

    wifi_state = _WIFI_STATE_CONNECTING;
    state_change_tick = xTaskGetTickCount();
    hookWifiConnecting();
    return true;
}

WifiNetwork::WifiNetwork()
:
  wifi_event_group(NULL),
  enabled(true),
  initialized(false),
  netif_initialized(false),
  event_loop_initialized(false),
  netif(nullptr),
  wifi_event_instance(NULL),
  ip_event_instance(NULL),
  wifi_state(_WIFI_STATE_DISCONNECTED),
  state_change_tick(0),
  wifiReconnectSemaphore(NULL)
{}


uint8_t WifiNetwork::getState()
{
    return wifi_state;
}


void WifiNetwork::reconnectNotAlive()
{
    if (!enabled)
    {
        printUartW(LOG_TAG, "reconnectNotAlive() ignorado: WiFi desactivado por el usuario");
        return;
    }

    if (!initialized)
    {
        return;
    }

    TickType_t now = xTaskGetTickCount();

    // 1) Sano: conectado y realmente asociado al AP.
    if (wifi_state == _WIFI_STATE_CONNECTED)
    {
        wifi_ap_record_t ap_info;
        if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK)
        {
            return;
        }
        // Asociación perdida sin evento: pasamos a desconectado para que
        // el flujo de abajo lo recupere.
        wifi_state = _WIFI_STATE_DISCONNECTED;
        state_change_tick = now;
        hookWifiChangeToUnconnected();
    }

    // 2) WATCHDOG: demasiado tiempo en CONNECTING significa que el driver se
    //    ha quedado bloqueado sin emitir eventos. Reiniciamos la pila WiFi
    //    (equivale a un reinicio del subsistema, sin apagar el ESP32).
    if (wifi_state == _WIFI_STATE_CONNECTING &&
        (now - state_change_tick) >= pdMS_TO_TICKS(WIFI_CONNECTING_WATCHDOG_MS))
    {
        printUartE(LOG_TAG, "STA bloqueada en CONNECTING (%lu ms). Reiniciando pila WiFi...",
                   (unsigned long)(now - state_change_tick));
        wifi_state = _WIFI_STATE_CONNECTING;
        state_change_tick = now;
        hookWifiConnecting();

        esp_wifi_disconnect();
        esp_wifi_stop();
        vTaskDelay(pdMS_TO_TICKS(200));
        // esp_wifi_start() dispara WIFI_EVENT_STA_START -> esp_wifi_connect()
        esp_err_t err = esp_wifi_start();
        if (err != ESP_OK)
        {
            printUartE(LOG_TAG, "esp_wifi_start() falló en watchdog: %s", esp_err_to_name(err));
            wifiSetLed(WIFI_STATE_DISCONNECTED);
        }
        return;
    }

    // 3) DISCONNECTED: nudge periódico por si el manejador de eventos no está
    //    reintentando (p. ej. la tarea de backoff no llegó a crearse).
    if (wifi_state == _WIFI_STATE_DISCONNECTED)
    {
        static TickType_t last_nudge = 0;
        if (now - last_nudge < pdMS_TO_TICKS(30000)) return;
        last_nudge = now;

        printUartW(LOG_TAG, "WiFi DISCONNECTED. Nudge de reconexión...");
        reconnectAttempt();
    }
}


std::string WifiNetwork::getStrIp()
{
    if (!netif) return "";

    char ip[20];
    esp_netif_ip_info_t ip_info;

    if (esp_netif_get_ip_info(netif, &ip_info) == ESP_OK)
    {
        snprintf(ip, sizeof(ip), IPSTR, IP2STR(&ip_info.ip));
        return std::string(ip);
    }
    else
        return "";
}


std::string WifiNetwork::getStrInfo()
{
    std::string buffer;

    if (!netif)
        return "❌ No se pudo obtener la interfaz de red.\n\r";

    wifi_ap_record_t ap_info;
    if (esp_wifi_sta_get_ap_info(&ap_info) == ESP_OK)
    {
        char ssid_safe[33] = {0};
        strncpy(ssid_safe, (const char*)ap_info.ssid, sizeof(ssid_safe) - 1);

        buffer += "📶 SSID: " + std::string(ssid_safe) + "\n\r";
        buffer += "📡 Canal: " + std::to_string(ap_info.primary) + "\n\r";
        buffer += "📈 Intensidad: " + std::to_string(ap_info.rssi) + " dBm\n\r";
    }
    else
        return "⚠️ No conectado a ningún SSID\n\r";

    esp_netif_ip_info_t ip_info;
    char ip[20] = {0}, mask[20] = {0}, gw[20] = {0};
    if (esp_netif_get_ip_info(netif, &ip_info) == ESP_OK)
    {
        snprintf(ip, sizeof(ip), IPSTR, IP2STR(&ip_info.ip));
        snprintf(mask, sizeof(mask), IPSTR, IP2STR(&ip_info.netmask));
        snprintf(gw, sizeof(gw), IPSTR, IP2STR(&ip_info.gw));

        buffer += "🌐 IP:      " + std::string(ip) + "\n\r";
        buffer += "🛡️  MASK:    " + std::string(mask) + "\n\r";
        buffer += "🚪 GATEWAY: " + std::string(gw) + "\n\r";
    }
    else
        buffer += "⚠️ IP no disponible\n\r";

    esp_netif_dns_info_t dns;
    char dns_ip[16] = {0};
    if (esp_netif_get_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns) == ESP_OK && dns.ip.type == IPADDR_TYPE_V4)
    {
        snprintf(dns_ip, sizeof(dns_ip), IPSTR, IP2STR(&dns.ip.u_addr.ip4));
        buffer += "🔎 DNS:     " + std::string(dns_ip) + "\n\r";
    }

    return buffer;
}


void WifiNetwork::printInfo(bool directUartPrint)
{
    if (directUartPrint)
        printUart("III Wifi connected:\n\r%s", getStrInfo().c_str());
    else
        printUartI(LOG_TAG, "\n\r%s", getStrInfo().c_str());
}





void WifiNetwork::event_handler_thunk(
    void* arg,
    esp_event_base_t event_base,
    int32_t event_id,
    void* event_data
)
{
    WifiNetwork* self = static_cast<WifiNetwork*>(arg);
    if (self) self->event_handler(event_base, event_id, event_data);
}


void WifiNetwork::event_handler(esp_event_base_t event_base, int32_t event_id, void* /*event_data*/)
{
    static uint8_t retry_count = 0; // 🔧 para reconexión automática
    static bool delayed_reconnect_pending = false;

    if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_START)
    {
        wifi_state = _WIFI_STATE_CONNECTING;
        state_change_tick = xTaskGetTickCount();
        hookWifiConnecting();
        initialized = true; // 🔧 se marca al iniciar conexión
        printUartI(LOG_TAG, "🔌 WiFi iniciado, intentando conectar...");
        esp_wifi_connect();
    }
    else if (event_base == WIFI_EVENT && event_id == WIFI_EVENT_STA_DISCONNECTED)
    {
        wifi_state = _WIFI_STATE_DISCONNECTED;
        state_change_tick = xTaskGetTickCount();
        // El stack sigue inicializado; solo se perdió el enlace.
        initialized = true;
        hookWifiChangeToUnconnected();

        if (retry_count < 5)
        {
            printUartW(LOG_TAG, "Conexión perdida. Reintentando (%d/5)...", retry_count + 1);
            reconnectAttempt();
            retry_count++;
        }
        else
        {
            printUartE(LOG_TAG, "Conexión fallida tras múltiples intentos. Reintento en 30s.");
            if (wifi_event_group) xEventGroupSetBits(wifi_event_group, WIFI_FAIL_BIT);
            wifiSetLed(WIFI_STATE_DISCONNECTED);

            if (!delayed_reconnect_pending)
            {
                delayed_reconnect_pending = true;
                static WifiBackoffArgs backoff_args = { this, &delayed_reconnect_pending };
                xTaskCreate([](void* arg)
                {
                    WifiBackoffArgs* a = static_cast<WifiBackoffArgs*>(arg);
                    vTaskDelay(pdMS_TO_TICKS(30000));
                    printUartW(LOG_TAG, "Intentando reconexión WiFi tras backoff...");
                    a->self->reconnectAttempt();
                    *a->pending = false;
                    vTaskDelete(NULL);
                }, "wifi_reconnect_backoff", 3072, &backoff_args, 4, NULL);
            }

            retry_count = 0;
        }
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_GOT_IP)
    {
        wifi_state = _WIFI_STATE_CONNECTED;
        state_change_tick = xTaskGetTickCount();
        initialized = true;
        printUartI(LOG_TAG, "Conectado y con IP asignada.");
        retry_count = 0;
        if (wifi_event_group)
        {
            xEventGroupSetBits(wifi_event_group, WIFI_CONNECTED_BIT);
        }
        applyConfigDnsBackup(netif);
        Wifi.printInfo(true);
        hookWifiChangeToConnected();
        wifiSetLed(WIFI_STATE_CONNECTED);
    }
    else if (event_base == IP_EVENT && event_id == IP_EVENT_STA_LOST_IP)
    {
        wifi_state = _WIFI_STATE_DISCONNECTED;
        state_change_tick = xTaskGetTickCount();
        printUartW(LOG_TAG, "IP perdida. Reintentando asociacion WiFi...");
        hookWifiChangeToUnconnected();
        reconnectAttempt();
    }
}


void WifiNetwork::connect()
{
    enabled = true;

    if (initialized)
    {
        printUartW(LOG_TAG, "connect() ya está activo. Se ignora.");
        return;
    }

    bool configWifiEnable = getConfigWifiEnable();
    std::string configSsidStr       = getConfigWifiSsid();
    std::string configPassStr       = getConfigWifiPass();

    if (!configWifiEnable)
    {
        wifiSetLed(WIFI_STATE_DISCONNECTED);
        printUartI(LOG_TAG, "NETWORK_ENABLE = 0 → WiFi desactivado");
        return;
    }

    if (configSsidStr.empty() || configPassStr.empty())
    {
        wifiSetLed(WIFI_STATE_DISCONNECTED);
        printUartE(LOG_TAG, "SSID o contraseña vacíos. Se aborta.");
        return;
    }

    printUartI(LOG_TAG, "Intentando conectar a '%s'...", configSsidStr.c_str());

    if (!wifi_event_group)
    {
        wifi_event_group = xEventGroupCreate();
        if (!wifi_event_group)
        {
            wifiSetLed(WIFI_STATE_DISCONNECTED);
            printUartE(LOG_TAG, "No se pudo crear wifi_event_group");
            return;
        }
    }

    // 🔧 Inicializar semáforo de reconexión
    if (!wifiReconnectSemaphore)
    {
        wifiReconnectSemaphore = xSemaphoreCreateBinary();
        if (wifiReconnectSemaphore)
            xSemaphoreGive(wifiReconnectSemaphore); // 🔧 inicialización del semáforo
        else
        {
            wifiSetLed(WIFI_STATE_DISCONNECTED);
            printUartE(LOG_TAG, "No se pudo crear wifiReconnectSemaphore");
            return;
        }
    }

    if (!netif_initialized)
    {
        ESP_ERROR_CHECK(esp_netif_init());
        netif_initialized = true;
    }

    if (!event_loop_initialized) 
    {
        esp_err_t err = esp_event_loop_create_default();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
        {
            wifiSetLed(WIFI_STATE_DISCONNECTED);
            printUartE(LOG_TAG, "Error creando loop de eventos: %s", esp_err_to_name(err));
            return;
        }
        event_loop_initialized = true;
    }

    if (!netif)
    {
        netif = esp_netif_create_default_wifi_sta();
        if (!netif)
        {
            wifiSetLed(WIFI_STATE_DISCONNECTED);
            printUartE(LOG_TAG, "esp_netif_create_default_wifi_sta() devolvió NULL");
            return;
        }
    }

    std::string wifiHostname = getConfigWifiHostname();
    if (!wifiHostname.empty()) esp_netif_set_hostname(netif, wifiHostname.c_str());

    // 🔧 Reinicio defensivo por si quedaban restos
    wifi_mode_t mode;
    if (esp_wifi_get_mode(&mode) == ESP_OK)
    {
        esp_wifi_stop();
        esp_wifi_deinit();
        vTaskDelay(pdMS_TO_TICKS(100));
    }

    // IP estática: va DESPUÉS del stop defensivo, porque esp_wifi_stop() baja la
    // interfaz y esp_netif borra la IPv4 (netif_set_addr a 0.0.0.0), dejando la
    // IP estática sin efecto en las reconexiones.
    if (getConfigWifiDinamicEnable())
    {
        esp_netif_dhcpc_stop(netif);

        const std::string ipStr   = getConfigWifiDinamicIp();
        const std::string maskStr = getConfigWifiDinamicMask();
        const std::string gwStr   = getConfigWifiDinamicGw();
        const std::string dnsStr  = getConfigWifiDinamicDns();

        if (!isGatewayInSubnet(ipStr, maskStr, gwStr))
        {
            printUartE(LOG_TAG, "IP estática incoherente: IP %s / MASK %s y GATEWAY %s no comparten subred. "
                                "Sin ruta a Internet no habrá DNS ni OTA (revisa CFG_NETWORK_DINAMIC_GATEWAY)",
                       ipStr.c_str(), maskStr.c_str(), gwStr.c_str());
        }

        esp_netif_ip_info_t ip_info = {};
        ip_info.ip.addr      = ipaddr_addr(ipStr.c_str());
        ip_info.netmask.addr = ipaddr_addr(maskStr.c_str());
        ip_info.gw.addr      = ipaddr_addr(gwStr.c_str());
        esp_netif_set_ip_info(netif, &ip_info);

        const uint32_t dnsAddr = ipaddr_addr(dnsStr.c_str());
        if (dnsAddr != 0 && dnsAddr != IPADDR_NONE)
        {
            esp_netif_dns_info_t dns_info = {};
            dns_info.ip.u_addr.ip4.addr = dnsAddr;
            dns_info.ip.type = IPADDR_TYPE_V4;
            esp_netif_set_dns_info(netif, ESP_NETIF_DNS_MAIN, &dns_info);
        }
    }

    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_wifi_set_storage(WIFI_STORAGE_RAM);

    if (!wifi_event_instance)
        esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &event_handler_thunk, this, &wifi_event_instance);

    if (!ip_event_instance)
        esp_event_handler_instance_register(IP_EVENT, ESP_EVENT_ANY_ID, &event_handler_thunk, this, &ip_event_instance);

    wifi_config_t wifi_config;
    fillStaConfig(&wifi_config, configSsidStr, configPassStr);

    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());

    // Evita latencias adicionales de power-save durante asociación y tráfico inicial.
    esp_err_t ps_err = esp_wifi_set_ps(WIFI_PS_NONE);
    if (ps_err != ESP_OK)
    {
        printUartW(LOG_TAG, "esp_wifi_set_ps(WIFI_PS_NONE) falló: %s", esp_err_to_name(ps_err));
    }

    wifi_state = _WIFI_STATE_CONNECTING;
    state_change_tick = xTaskGetTickCount();
    initialized = true;

    EventBits_t bits = xEventGroupWaitBits(
        wifi_event_group,
        WIFI_CONNECTED_BIT | WIFI_FAIL_BIT,
        pdFALSE,
        pdFALSE,
        WIFI_CONNECT_TIMEOUT
    );

    if (bits & WIFI_CONNECTED_BIT)
    {
        wifiSetLed(WIFI_STATE_CONNECTED);
        printUartI(LOG_TAG, "Conexión inicial exitosa");
    }
    else if (bits & WIFI_FAIL_BIT)
    {
        wifiSetLed(WIFI_STATE_DISCONNECTED);
        printUartE(LOG_TAG, "Fallo de conexión");
    }
    else
    {
        wifiSetLed(WIFI_STATE_DISCONNECTED);
        printUartW(LOG_TAG, "Timeout esperando conexión");
    }

    // Limpiar los bits para que no queden obsoletos (el wait anterior no los
    // limpia con clearOnExit=false).
    if (wifi_event_group)
    {
        xEventGroupClearBits(wifi_event_group, WIFI_CONNECTED_BIT | WIFI_FAIL_BIT);
    }
}


void WifiNetwork::disconnect()
{
    enabled = false;
    initialized = false;
    printUartI(LOG_TAG, "Desconectando WiFi manualmente...");

    esp_wifi_disconnect();
    esp_wifi_stop();
    esp_wifi_deinit();

    if (wifi_event_instance)
    {
        esp_event_handler_instance_unregister(WIFI_EVENT, ESP_EVENT_ANY_ID, wifi_event_instance);
        wifi_event_instance = NULL;
    }

    if (ip_event_instance)
    {
        esp_event_handler_instance_unregister(IP_EVENT, ESP_EVENT_ANY_ID, ip_event_instance);
        ip_event_instance = NULL;
    }

    if (netif)
    {
        esp_netif_destroy(netif);
        netif = nullptr;
    }

    if (netif_initialized)
    {
        printUartI(LOG_TAG, "Desactivando esp_netif...");
        esp_err_t err = esp_netif_deinit();
        if (err == ESP_OK)
        {
            netif_initialized = false;
        }
        else
        {
            printUartW(LOG_TAG, "esp_netif_deinit() falló: %s", esp_err_to_name(err));
        }
    }

    if (wifi_event_group)
    {
        vEventGroupDelete(wifi_event_group);
        wifi_event_group = NULL;
    }

    wifi_state = _WIFI_STATE_DISCONNECTED;
    state_change_tick = xTaskGetTickCount();
    wifiSetLed(WIFI_STATE_DISCONNECTED);
}


std::string WifiNetwork::getStrScan()
{
    // Ojo: usamos "\n" (no "\n\r") para separar líneas. Este string se muestra
    // tanto en el monitor serie como en el HTML del webapp (white-space: pre-wrap),
    // y ahí "\n\r" se interpreta como DOS saltos de línea (una línea en blanco).
    std::string result;

    result += "Iniciando escaneo...\n";

    wifi_mode_t current_mode;
    if (esp_wifi_get_mode(&current_mode) != ESP_OK || current_mode != WIFI_MODE_STA)
    {
        esp_err_t err_mode = esp_wifi_set_mode(WIFI_MODE_STA);
        if (err_mode != ESP_OK)
        {
            result += "esp_wifi_set_mode(WIFI_MODE_STA) falló: ";
            result += esp_err_to_name(err_mode);
            result += "\n";
            return result;
        }
        esp_err_t err_start = esp_wifi_start();
        if (err_start != ESP_OK)
        {
            result += "esp_wifi_start() falló: ";
            result += esp_err_to_name(err_start);
            result += "\n";
            return result;
        }
    }

    wifi_scan_config_t scan_config = {};
    scan_config.show_hidden = true;
    scan_config.scan_type = WIFI_SCAN_TYPE_ACTIVE;
    scan_config.scan_time.active.min = 100;
    scan_config.scan_time.active.max = 300;

    if (esp_wifi_scan_start(&scan_config, true) != ESP_OK)
    {
        result += "esp_wifi_scan_start() falló\n";
        return result;
    }

    uint16_t number = 0;
    if (esp_wifi_scan_get_ap_num(&number) != ESP_OK || number == 0)
    {
        result += "No se encontraron redes.\n";
        return result;
    }

    wifi_ap_record_t* ap_info = (wifi_ap_record_t*)malloc(sizeof(wifi_ap_record_t) * number);
    if (!ap_info)
    {
        result += "malloc() falló para ap_info\n";
        return result;
    }

    esp_err_t err = esp_wifi_scan_get_ap_records(&number, ap_info);
    if (err != ESP_OK)
    {
        result += "esp_wifi_scan_get_ap_records() falló: ";
        result += esp_err_to_name(err);
        result += "\n";
        free(ap_info);
        return result;
    }

    result += "Redes encontradas: " + std::to_string(number) + "\n";
    for (uint8_t i = 0; i < number; i++)
    {
        char ssid_safe[33] = {0};
        strncpy(ssid_safe, (const char*)ap_info[i].ssid, sizeof(ssid_safe) - 1);

        result += "[" + std::to_string(i + 1) + "] SSID: " + std::string(ssid_safe)
                + " | RSSI: " + std::to_string(ap_info[i].rssi)
                + " | Canal: " + std::to_string(ap_info[i].primary) + "\n";
    }

    free(ap_info);
    return result;
}


void WifiNetwork::scan(bool directUartPrint)
{
    std::string out = getStrScan();
    if (directUartPrint)
        printUart("%s", out.c_str());
    else
        printUartI(LOG_TAG, "%s", out.c_str());
}


#endif // CONFIG_COMPILE_WITH_NETWORK == 1
