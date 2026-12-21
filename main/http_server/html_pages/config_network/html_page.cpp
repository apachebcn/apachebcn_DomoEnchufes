/**
 * @file        main.cpp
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
#include "VERSION.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "webserver/webserver.h"
#include "html_template.h"
#include "helpers.h"

#include "wifi/wifi.h"
#include "ntp/ntp.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> vars;
    vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/config_network.css") + "'>";
    vars["WI"] = Wifi.getStrInfo();  // Texto plano; el JS lo formatea con saltos de línea

    // Estado y hora NTP para mostrarlos en la página de red
    vars["NTP_STATUS"] = Ntp.isSynchronized() ? "Sincronizada"
                       : (Ntp.isRunning() ? "Sincronizando..." : "Desactivado");
    vars["NTP_TIME"] = Ntp.getLocalTimeString();

    esp_err_t result = Webserver.handleStandardConfigPostPage(
        req,                            // cuerpo HTML
        html_template__config_network,  // template_body
        "Configuración Red",            // title
        vars                            // extra_vars
    );

    // Al guardar la configuración de red, relanzar la sincronización limitada NTP
    if (req->method == HTTP_POST)
    {
        Ntp.startSyncTask();
    }

    return result;
}


// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_network_get_uri = {
    .uri = "/config_network",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

// Se ha de registrar en webserver_register_uri.cpp (POST)
// Se ha de incluir en webserver_register_uri.h (POST)
// Se ha de incluir este fichero en CMakeLists.txt (POST)
httpd_uri_t config_network_post_uri = {
    .uri = "/config_network",
    .method = HTTP_POST,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
