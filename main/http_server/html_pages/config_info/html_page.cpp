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

#include "config_var/config_var.h"
#include "webserver/webserver.h"
#include "helpers.h"
#include "ntp/ntp.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "html_template.h"
#include "VERSION.h"


static esp_err_t handle_this_page(httpd_req_t* req)
{
    std::map<std::string, std::string> vars;
    vars["PAGE_CSS_TAG"] = "<link rel='stylesheet' href='" + vpsAssetUrl("/css/config_info.css") + "'>";

    // Tiempo despierto (solo duración; la etiqueta "Tiempo despierto:" en
    // negrita la pone la plantilla, igual que el resto de filas).
    uint64_t uptime_sec = esp_timer_get_time() / 1000000;
    char uptimeBuf[80];
    snprintf(uptimeBuf, sizeof(uptimeBuf),
             "%lu dias, %lu horas, %lu minutos, %lu segundos.",
             (uint32_t)(uptime_sec / 86400),
             (uint32_t)((uptime_sec % 86400) / 3600),
             (uint32_t)((uptime_sec % 3600) / 60),
             (uint32_t)(uptime_sec % 60));
    vars["UPTIME"] = uptimeBuf;

    vars["LOCAL_TIME"] = Ntp.getLocalTimeString();
    vars["C_51"] = ConfigVar::getValueByIdOrUndefined(51);

    // Info que antes vivía en el footer (footer eliminado).
    vars["VERSION_TITLE"] = std::string("DomoEnchufes ") + versionGetDisplay();
    vars["MEM"] = std::to_string(esp_get_free_heap_size() / 1024) + " Kb";

    // Carpeta del firmware: CFG_OTA_URL (o default) + OTA_SERVER_PATH.
    vars["FILES_FIRMWARE"] = otaFirmwareUrl();
    vars["FILES_ASSETS"] = vpsAssetsServerUrl();

    return Webserver.handleStandardConfigPostPage(
        req,                            // cuerpo HTML
        html_template__config_info,     // template_body
        "Información del Sistema",      // title
        vars                            // extra_vars
    );
}

// Se ha de registrar en webserver_register_uri.cpp (GET)
// Se ha de incluir en webserver_register_uri.h (GET)
// Se ha de incluir este fichero en CMakeLists.txt (GET)
httpd_uri_t config_info_get_uri = {
    .uri = "/config_info",
    .method = HTTP_GET,
    .handler = handle_this_page,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
