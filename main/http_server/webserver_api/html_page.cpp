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

#include <string>
#include "esp_err.h"
#include "esp_http_server.h"

static const char* LOG_TAG __attribute__((unused)) = "NETWORK";


#include "print_uart/print_uart.h"
#include "webserver_api.h"
#include "webserver/webserver.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    // Si no está logueado, se redirige a /login (isUserLoggedInOr401 ya responde)
    if (Webserver.isUserLoggedInOr401(req) != ESP_OK)
    {
        return ESP_FAIL;
    }

    // Respuestas dinámicas (JSON/HTML): no cachear en el navegador
    Webserver.setNoCacheHeaders(req);

    printUartI(LOG_TAG, "El navegador ha solicitado: %s", req->uri);

    std::string action = Webserver.getReqVar(req, "action");
    if (action.empty())
    {
        printUartI(LOG_TAG, "Falta parámetro action");
        return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Error 400 - Missing 'action' parameter");
    }

    // Ejecutar acción
    std::string html_response;
    printUartI(LOG_TAG, "Encolar acción: '%s'", action.c_str());
    bool result = add_html_action(action, html_response, req);

    if (!result) return httpd_resp_send_err(req, HTTPD_400_BAD_REQUEST, "Error 400 - Unknown action");

    // Devuelvo respuesta al navegador
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    if (!html_response.empty()) return httpd_resp_sendstr(req, html_response.c_str());
    return httpd_resp_send(req, "OK", HTTPD_RESP_USE_STRLEN);
}


// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t webserver_api_uri = {
    .uri = "/webserver_api",               // ruta del navegador
    .method = HTTP_GET,             // método HTTP
    .handler = handle_this_page,    // función que genera el HTML
    .user_ctx = NULL                // contexto del usuario
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
