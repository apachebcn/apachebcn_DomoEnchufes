/**
 * @file        html_page.cpp
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#include "VERSION.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "config_var/config_var.h"
#include "webserver/webserver.h"
#include "html_template.h"
#include "helpers.h"
#include "relays595/relays595.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> vars;
    vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/config_debug.css") + "'>";

    esp_err_t result = Webserver.handleStandardConfigPostPage(
        req,                        // cuerpo HTML
        html_template__config_log,  // template_body
        "Configuración Debug",      // title
        vars                        // extra_vars
    );

    // CFG_INHIBITE_RELAYS se aplica al guardar (pruebas sin conmutar relés)
    if (req->method == HTTP_POST && result == ESP_OK)
    {
        Relays595.setInhibited(ConfigVar::getValueBoolByName("CFG_INHIBITE_RELAYS"));
    }

    return result;
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_debug_get_uri = {
    .uri = "/config_debug",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

// Se ha de registrar en webserver_register_uri.cpp (POST)
// Se ha de incluir en webserver_register_uri.h (POST)
// Se ha de incluir este fichero en CMakeLists.txt (POST)
httpd_uri_t config_debug_post_uri = {
    .uri = "/config_debug",
    .method = HTTP_POST,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
