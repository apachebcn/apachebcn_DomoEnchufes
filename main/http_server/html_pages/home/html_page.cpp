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
#include "html_template.h"
#include "helpers.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> vars;
    vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/home.css") + "'>";
    vars["title"] = "Home";
    vars["BUTTONS_JSON"] = ButtonsView::toJson();

    return Webserver.handleStandardConfigPostPage(
        req,                    // petición HTTP
        html_template__home,    // template_body
        "HOME",                 // title
        vars                    // extra_vars
    );
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t home_uri = {
    .uri = "/",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
