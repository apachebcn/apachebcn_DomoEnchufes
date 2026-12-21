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


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> extra_vars;
    extra_vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/config_security.css") + "'>";

    return Webserver.handleStandardConfigPostPage(
        req,                            // cuerpo HTML
        html_template__config_security, // template_body
        "Configuración de seguridad",   // title
        extra_vars                              // extra_vars
    );
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_security_get_uri = {
    .uri = "/config_security",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

// Se ha de registrar en webserver_register_uri.cpp (POST)
// Se ha de incluir en webserver_register_uri.h (POST)
// Se ha de incluir este fichero en CMakeLists.txt (POST)
httpd_uri_t config_security_post_uri = {
    .uri = "/config_security",
    .method = HTTP_POST,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
