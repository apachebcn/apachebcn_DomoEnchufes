/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-16
 * @license     MIT License
 *
 * @details
 * Handlers del login estándar por cookie:
 *   GET  /login   -> muestra el formulario (o redirige a "/" si ya hay sesión)
 *   POST /login   -> valida credenciales, crea sesión, fija cookie y redirige a "/"
 *   GET  /logout  -> destruye la sesión, borra la cookie y redirige a "/login"
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <string>
#include <vector>
#include <cstring>
#include <cctype>

#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "html_template.h"
#include "print_uart/print_uart.h"
#include "config_var/config_var.h"
#include "common_functions.h"
#include "webserver/webserver.h"
#include "webserver/webserver_session.h"
#include "VERSION.h"


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";


// ---- Render de la página de login (shell que carga los assets del VPS) ----
static void replaceAll(std::string& str, const std::string& from, const std::string& to)
{
    size_t p = 0;
    while ((p = str.find(from, p)) != std::string::npos)
    {
        str.replace(p, from.size(), to);
        p += to.size();
    }
}

static esp_err_t render_login_page(httpd_req_t* req, const char* error_msg, const std::string& redirect)
{
    std::string html = html_template__login;

    // Mensaje de error para el modelo JS (login.js lo pinta en la tarjeta)
    replaceAll(html, "%ERROR%", error_msg ? error_msg : "");

    // Destino tras validar (ya sanitizado): lo recoge login.js y lo mete en
    // un input hidden del formulario para volver a la página original.
    replaceAll(html, "%REDIRECT%", redirect);

    // Servidor de assets configurable (CFG_VPS_SERVER_ASSETS).
    replaceAll(html, "%C_184%", vpsAssetsServerUrl());

    // No cachear la página de login
    Webserver.setNoCacheHeaders(req);

    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_sendstr(req, html.c_str());
    return ESP_OK;
}


// Valida que el destino de redirección tras el login sea una ruta local segura
// (empieza por '/', no '//', sin '?' '#', sin caracteres raros). Si no, home.
static std::string sanitize_redirect(const std::string& raw)
{
    if (raw.empty() || raw[0] != '/' || raw.compare(0, 2, "//") == 0) return "/";
    std::string out;
    for (char c : raw)
    {
        if (std::isalnum((unsigned char)c) || c == '/' || c == '_' || c == '-' || c == '.')
            out += c;
        else
            return "/";
    }
    if (out.empty() || out.length() > 200) return "/";
    return out;
}


// ---- Lectura del body (application/x-www-form-urlencoded) ----
static bool read_post_body(httpd_req_t* req, std::string& out)
{
    size_t total = req->content_len;
    if (total == 0 || total > 1024) return false;

    std::vector<char> buf(total + 1);
    size_t offset = 0;
    while (offset < total)
    {
        int r = httpd_req_recv(req, buf.data() + offset, total - offset);
        if (r <= 0) return false;
        offset += (size_t)r;
    }
    buf[total] = '\0';
    out.assign(buf.data(), total);
    return true;
}


// ---- Validación de credenciales contra la configuración ----
static bool check_credentials(const std::string& user, const std::string& pass)
{
    std::string cfgUser = ConfigVar::getValueByName("CFG_NETWORK_WEBSERVER_USER");
    std::string cfgPass = ConfigVar::getValueByName("CFG_NETWORK_WEBSERVER_PASS");

    // Modo abierto: sin usuario ni contraseña configurados
    if (cfgUser.empty() && cfgPass.empty()) return true;

    return (user == cfgUser && pass == cfgPass);
}


// ---- GET /login ----
static esp_err_t handle_login_get(httpd_req_t* req)
{
    // Página original (¿redirect=...?) para volver a ella tras validar
    std::string redirect = sanitize_redirect(Webserver.getReqVar(req, "redirect"));

    // Ya autenticado -> a la página que pedía (o al home si no hay redirect)
    if (Webserver.isUserLoggedIn(req))
    {
        return Webserver.redirectToUrl(req, redirect.c_str());
    }
    return render_login_page(req, NULL, redirect);
}


// ---- POST /login ----
static esp_err_t handle_login_post(httpd_req_t* req)
{
    std::string body;
    if (!read_post_body(req, body))
    {
        return render_login_page(req, "Petición inválida. Inténtalo de nuevo.", "/");
    }

    std::string user;
    std::string pass;
    std::string redirect;

    // Parseo del formulario
    const char* cursor = body.c_str();
    while (*cursor)
    {
        const char* eq = strchr(cursor, '=');
        if (!eq) break;

        std::string key(cursor, eq - cursor);
        const char* val_start = eq + 1;
        const char* amp = strchr(val_start, '&');
        std::string value(val_start, amp ? (size_t)(amp - val_start) : strlen(val_start));

        std::string dkey = urlDecode(key);
        std::string dval = urlDecode(value);

        if (dkey == "user") user = dval;
        else if (dkey == "pass") pass = dval;
        else if (dkey == "redirect") redirect = dval;

        cursor = amp ? amp + 1 : val_start + value.size();
    }

    redirect = sanitize_redirect(redirect);

    if (user.empty() || pass.empty())
    {
        return render_login_page(req, "Faltan usuario o contraseña.", redirect);
    }

    if (!check_credentials(user, pass))
    {
        printUartW(LOG_TAG, "Login fallido para usuario '%s'", user.c_str());
        // Retraso para dificultar ataques por fuerza bruta
        vTaskDelay(pdMS_TO_TICKS(1000));
        return render_login_page(req, "Usuario o contraseña incorrectos.", redirect);
    }

    // Credenciales OK -> crear sesión y fijar cookie
    char token[WEBSERVER_SESSION_TOKEN_LEN + 1];
    if (!webserver_session_create(token, sizeof(token)))
    {
        printUartE(LOG_TAG, "No se pudo crear sesión (store lleno)");
        return render_login_page(req, "No se pudo crear la sesión. Inténtalo de nuevo.", redirect);
    }

    printUartI(LOG_TAG, "Login OK: usuario '%s'", user.c_str());

    // httpd_resp_set_hdr NO copia el string: el std::string debe vivir hasta que
    // redirectToUrl() envíe la respuesta (aquí mismo, en este scope).
    std::string set_cookie = webserver_session_build_cookie(
        token, WEBSERVER_SESSION_COOKIE_MAX_AGE_SEC);
    httpd_resp_set_hdr(req, "Set-Cookie", set_cookie.c_str());

    // Volver a la página desde la que se pidió el login (o al home si no hay redirect)
    return Webserver.redirectToUrl(req, redirect.c_str());
}


// ---- GET /logout ----
static esp_err_t handle_logout(httpd_req_t* req)
{
    char token[WEBSERVER_SESSION_TOKEN_LEN + 1];
    if (webserver_session_from_request(req, token, sizeof(token)))
    {
        webserver_session_destroy(token);
        printUartI(LOG_TAG, "Sesión cerrada (logout)");
    }

    // Borrar cookie (mismo aviso: el std::string debe vivir hasta el envío)
    std::string clear_cookie = webserver_session_build_cookie(NULL, 0);
    httpd_resp_set_hdr(req, "Set-Cookie", clear_cookie.c_str());
    return Webserver.redirectToUrl(req, "/login");
}


httpd_uri_t login_get_uri = {
    .uri = "/login",
    .method = HTTP_GET,
    .handler = handle_login_get,
    .user_ctx = NULL
};

httpd_uri_t login_post_uri = {
    .uri = "/login",
    .method = HTTP_POST,
    .handler = handle_login_post,
    .user_ctx = NULL
};

httpd_uri_t logout_uri = {
    .uri = "/logout",
    .method = HTTP_GET,
    .handler = handle_logout,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
