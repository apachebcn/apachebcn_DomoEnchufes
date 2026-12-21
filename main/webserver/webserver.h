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

#if CONFIG_COMPILE_WITH_NETWORK

#define WEBSERVER_SIZE_CHUNK 1024

#pragma once

#include <string>
#include <map>
#include <functional>
#include "esp_err.h"
#include "esp_http_server.h"

#include "custom/config.h"


class WebserverClass
{

    public:

        WebserverClass();
        ~WebserverClass();

        bool isActive();
        void start();
        void end();

        // Autenticación
        bool isUserLoggedIn(httpd_req_t* req);
        std::string getReqVar(httpd_req_t* req, const std::string& varName);
        esp_err_t redirectToUrl(httpd_req_t* req, const char* url);
        esp_err_t isUserLoggedInOr401(httpd_req_t* req);

        std::string getUptimeString();
        std::string formatBytesWithThousands(size_t value);

        esp_err_t sendHtmlChunked(httpd_req_t* req, const std::string& html);
        // post_save_vars: variables que dependen del resultado del guardado. Se
        // evalúan DESPUÉS de leer el POST; si se pasaran en extra_vars mostrarían
        // los valores anteriores al guardado.
        esp_err_t handleStandardConfigPostPage(
            httpd_req_t* req,
            const char* template_body,
            const std::string& title,
            const std::map<std::string,std::string>& extra_vars,
            const std::function<std::map<std::string,std::string>()>& post_save_vars = nullptr);

        // Resumen del último POST ("1208/1208 B, 108 valores"); vacío si no hubo POST
        std::string getLastPostInfo() const;

        // Fuerza cabeceras HTTP anti-caché en las respuestas dinámicas
        void setNoCacheHeaders(httpd_req_t* req);

    private:

        httpd_handle_t serverHandle;
        bool shutdownInProgress;

        // Diagnóstico del último POST (se muestra en el mensaje flash)
        size_t lastPostBytes;
        size_t lastPostExpected;
        size_t lastPostFields;

        bool paramsOk();


        std::string getConfig(const std::string& key);
        std::map<std::string,std::string> resolveCommonVarsFromTemplate(const std::string& template_text);
        bool setPostValues(httpd_req_t* req, bool taskNotify);

        // Debug helpers
        void debugPageStart(const char* func_name, httpd_req_t* req);
        void debugPageEnd(const char* func_name, httpd_req_t* req);
};

extern WebserverClass Webserver;

#endif // CONFIG_COMPILE_WITH_NETWORK
