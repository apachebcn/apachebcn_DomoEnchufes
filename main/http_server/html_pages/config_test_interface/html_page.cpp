/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#include "VERSION.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "webserver/webserver.h"
#include "config_var/config_var.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "html_template.h"
#include "helpers.h"


// Valor actual del interruptor: se calcula DESPUÉS de leer el POST
// (post_save_vars), para que la página muestre lo recién guardado.
static std::map<std::string, std::string> buildPageVars()
{
    std::map<std::string, std::string> vars;
    vars["INTERFACE_ENABLE"] = ConfigVar::getValueBoolByName("CFG_INTERFACE_ENABLE") ? "1" : "0";

    return vars;
}


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> extra_vars;
    extra_vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/hw_status.css") + "'>";

    esp_err_t result = Webserver.handleStandardConfigPostPage(
        req,                        // petición HTTP
        html_template__config_test_interface,      // template_body
        "Test placa interface",                  // title
        extra_vars,                         // extra_vars
        buildPageVars                       // post_save_vars
    );

    // Al guardar, el cambio de CFG_INTERFACE_ENABLE se aplica en caliente
    // (re-inicializa el bus del panel, sin reiniciar el ESP32).
    if (req->method == HTTP_POST && result == ESP_OK)
    {
        shiftbusApplyConfig();
    }

    return result;
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_test_interface_uri = {
    .uri = "/config_test_interface",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

// Se ha de registrar en webserver_register_uri.cpp (POST)
// Se ha de incluir en webserver_register_uri.h (POST)
// Se ha de incluir este fichero en CMakeLists.txt (POST)
httpd_uri_t config_test_interface_post_uri = {
    .uri = "/config_test_interface",
    .method = HTTP_POST,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
