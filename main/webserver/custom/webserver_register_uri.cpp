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


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";


#if CONFIG_COMPILE_WITH_NETWORK == 1


#include "print_uart/print_uart.h"
#include "../webserver.h"
#include "./webserver_register_uri.h"

esp_err_t not_found_handler(httpd_req_t* req)
{
    const char* response = "<html><body><h1>404 - Página no encontrada</h1></body></html>";
    httpd_resp_send(req, response, HTTPD_RESP_USE_STRLEN);
    return ESP_OK;
}


void register_uri(httpd_handle_t server, const httpd_uri_t* uri)
{
    esp_err_t err = httpd_register_uri_handler(server, uri);
    if (err == ESP_OK)
    {
        printUartI(LOG_TAG, "✅ URI registrada: %s", uri->uri);
    }
    else if (err == ESP_ERR_HTTPD_HANDLERS_FULL)
    {
        printUartE(LOG_TAG, "❌ No hay más slots para registrar URI: %s", uri->uri);
    }
    else if (err == ESP_ERR_HTTPD_HANDLER_EXISTS)
    {
        printUartE(LOG_TAG, "⚠️ URI ya registrada: %s", uri->uri);
    }
    else
    {
        printUartE(LOG_TAG, "❌ Error al registrar URI %s: %s", uri->uri, esp_err_to_name(err));
    }
}


void register_uris(httpd_handle_t server)
{

    // HTML PAGES

    // LOGIN / LOGOUT (login estándar por cookie)
    // uri = "/login" (GET), "/login" (POST), "/logout" (GET)
    register_uri(server, &login_get_uri);
    register_uri(server, &login_post_uri);
    register_uri(server, &logout_uri);

    // HOME PAGE
    // uri = "/"
    register_uri(server, &home_uri);

    // CONFIG PAGE - Buttons
    // uri = "/config_buttons"
    register_uri(server, &config_buttons_get_uri);
    register_uri(server, &config_buttons_post_uri);

    // CONFIG PAGE - Network
    // uri = "/config_network"
    register_uri(server, &config_network_get_uri);
    register_uri(server, &config_network_post_uri);

    // CONFIG PAGE - Info
    // uri: "/config_info"
    register_uri(server, &config_info_get_uri);

    // CONFIG PAGE - Security
    // uri: "/config_security"
    register_uri(server, &config_security_get_uri);
    register_uri(server, &config_security_post_uri);

    // CONFIG PAGE - Test
    //uri: "/config_test"
    register_uri(server, &config_test_uri);

    // uri: "/config_test_main"
    register_uri(server, &config_test_main_uri);

    // uri: "/config_test_interface"
    register_uri(server, &config_test_interface_uri);
    register_uri(server, &config_test_interface_post_uri);

    // CONFIG PAGE - Debug
    // uri: "/config_debug"
    register_uri(server, &config_debug_get_uri);
    register_uri(server, &config_debug_post_uri);

    // CONFIG PAGE - Firmware
    // uri: "/config_firmware"
    register_uri(server, &config_firmware_get_uri);
    register_uri(server, &config_firmware_post_uri);

    // CONFIG PAGE - Firmware Downloading
    // uri: "/config_firmware_downloading"
    register_uri(server, &config_firmware_downloading_get_uri);

    // HTML ACTIONS
    // uri: "/webserver_api"
    register_uri(server, &webserver_api_uri);

    // API por apikey
    // uri: "/get", "/set"
    register_uri(server, &api_get_uri);
    register_uri(server, &api_set_uri);

}

#endif
