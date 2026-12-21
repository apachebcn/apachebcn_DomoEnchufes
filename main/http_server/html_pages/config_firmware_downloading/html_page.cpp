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


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "webserver/webserver.h"
#include "helpers.h"
#include "html_template.h"
#include "VERSION.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    // Esta página no usa assets propios, pero el header común sí: hay que dar
    // el valor de C_184 (servidor de assets) porque el body no lo contiene.
    std::map<std::string, std::string> extra_vars;
    extra_vars["C_184"] = vpsAssetsServerUrl();

    return Webserver.handleStandardConfigPostPage(
        req,                                            // cuerpo HTML
        html_template__config_firmware_downloading,     // template_body
        "Descargando Firmware",                         // title
        extra_vars                                      // extra_vars
    );
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_firmware_downloading_get_uri = {
    .uri = "/config_firmware_downloading",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
