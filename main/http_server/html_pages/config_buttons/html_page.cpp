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

#include <map>
#include <string>

#include "webserver/webserver.h"
#include "http_server/buttons_view.h"
#include "config_var/config_var.h"
#include "html_template.h"
#include "helpers.h"


// Variables del modelo: dependen del resultado del guardado, así que se calculan
// DESPUÉS de leer el POST (si no, la página mostraría los valores anteriores).
static std::map<std::string, std::string> buildPageVars()
{
    std::map<std::string, std::string> vars;
    vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/config_buttons.css") + "'>";
    vars["BUTTONS_JSON"] = ButtonsView::toJson();
    vars["BEEP_ON_BUTTON"] = ConfigVar::getValueBoolByName("CFG_BEEP_ON_BUTTON") ? "1" : "0";
    vars["BEEP_ON_BOOT"] = ConfigVar::getValueBoolByName("CFG_BEEP_ON_BOOT") ? "1" : "0";
    vars["BUTTON_OFF_KEEP_ON"] = ConfigVar::getValueByName("CFG_BUTTON_OFF_KEEP_ON");

    return vars;
}


static esp_err_t handle_this_page(httpd_req_t* req)
{
    return Webserver.handleStandardConfigPostPage(
        req,                            // petición HTTP
        html_template__config_buttons,  // template_body
        "Configuración Botones",        // title
        {},                             // extra_vars (se calculan tras el POST)
        buildPageVars                   // post_save_vars
    );
}


// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_buttons_get_uri = {
    .uri = "/config_buttons",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

// Se ha de registrar en webserver_register_uri.cpp (POST)
// Se ha de incluir en webserver_register_uri.h (POST)
// Se ha de incluir este fichero en CMakeLists.txt (POST)
httpd_uri_t config_buttons_post_uri = {
    .uri = "/config_buttons",
    .method = HTTP_POST,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
