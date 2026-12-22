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

#include <map>
#include <string>

#include "webserver_api.h"
#include "print_uart/print_uart.h"
#include "config_var/config_var.h"
#include "common_functions.h"
#include "http_server/buttons_view.h"
#include "http_server/hardware_view.h"
#include "shiftbus_165_595/shiftbus.h"
#include "shiftbus_165_595/shiftbutton.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "shiftbus_165_595/custom/shiftbus_actions.h"
#include "relays595/relays595.h"
#include "wifi/wifi.h"
#include "tasks/task_lazy_actions.h"
#include "webserver/webserver.h"
#include "ota_update/ota_update.h"


std::string webserver_action_scan_wifi()
{
    std::string html = Wifi.getStrScan();
    // Validar que no esté vacío
    if (html.empty())
    {
        printUartE(LOG_TAG, "scan_wifi returned empty content");
        html = "<div class='error'>Error al escanear redes WiFi</div>";
    }

    return html;
}


bool add_html_action(const std::string& action, std::string& html_response, httpd_req_t* req)
{
    // El retorno indica a su llamante si se ha encontrado o no la acción

    if (action == "reboot")
    {
        cue_lazy_action_reboot("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    else if (action == "clear_config")
    {
        cue_lazy_action_config_clear("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    else if (action == "clear_config_no_network")
    {
        cue_lazy_action_config_clear_no_network("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    else if (action == "scan_wifi")
    {
        html_response = webserver_action_scan_wifi();
        return true;  // Acción encontrada
    }
    #if CONFIG_COMPILE_WITH_NETWORK
    else if (action == "ota_version")
    {
        html_response = "Versión OTA: " + OtaUpdate::getVersion();
        return true;  // Acción encontrada
    }
    else if (action == "ota_update")
    {
        cue_lazy_action_ota_update("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    #endif
    else if (action == "test_leds")
    {
        cue_lazy_action_test_leds("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    else if (action == "test_relays")
    {
        cue_lazy_action_test_relays("add_html_action");
        html_response = "Comando recibido OK";
        return true;  // Acción encontrada
    }
    else if (action == "buttons_json")
    {
        // Modelo de los 12 botones (config + estado) para refrescar la página sin recargar
        html_response = ButtonsView::toJson();
        return true;  // Acción encontrada
    }
    else if (action == "button_long")
    {
        // ?action=button_long&n=1..13 → pulsación larga del botón n (propagación)
        std::string nStr = Webserver.getReqVar(req, "n");
        int n = std::atoi(nStr.c_str());

        ShiftButtonClass* button = shiftbusPanel().getButton(static_cast<size_t>(n) - 1);
        if (n < 1 || button == nullptr)
        {
            printUartE(LOG_TAG, "button_long: botón fuera de rango '%s'", nStr.c_str());
            html_response = "ERROR";
            return true;
        }

        button_long_closed_action(button->getName());
        html_response = "OK";
        return true;  // Acción encontrada
    }
    else if (action == "hw_status")
    {
        // Estado completo del hardware para la página de test (JSON)
        html_response = HardwareView::toJson();
        return true;  // Acción encontrada
    }
    else if (action == "button_toggle")
    {
        // ?action=button_toggle&n=1..12 → devuelve el nuevo estado "1"/"0"
        std::string nStr = Webserver.getReqVar(req, "n");
        int n = std::atoi(nStr.c_str());
        if (n < 1 || n > ButtonsView::BUTTONS_VIEW_TOTAL)
        {
            printUartE(LOG_TAG, "button_toggle: botón fuera de rango '%s'", nStr.c_str());
            html_response = "ERROR";
            return true;
        }

        ShiftButtonClass* button = shiftbusPanel().getButton(static_cast<size_t>(n) - 1);
        if (button == nullptr)
        {
            printUartE(LOG_TAG, "button_toggle: no existe el botón %d", n);
            html_response = "ERROR";
            return true;
        }

        if (!shiftbusTogglePlug(button, "web"))
        {
            printUartW(LOG_TAG, "button_toggle: %s ignorado (retardo de %d ms tras el apagado)",
                       button->getName().c_str(), SHIFTBUS_MIN_SWITCH_MS);
        }
        // Se devuelve el estado real de los relés, no una copia interna
        html_response = shiftbusPlugIsOn(static_cast<uint8_t>(n)) ? "1" : "0";
        return true;
    }
    else if (action == "all_off")
    {
        shiftbusAllOff();
        printUartI(LOG_TAG, "all_off: todos los relés a OFF");
        html_response = "OK";
        return true;
    }
    // Si no se encontró la acción
    printUartE(LOG_TAG, "add_html_action: Comando no está en add_html_action: '%s'", action.c_str());
    html_response = "Comando no está en add_html_action";
    return false;  // Acción no encontrada
}

#endif