/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-16
 * @license     MIT License
 *
 * @details
 * Template de la página de login (login estándar con cookies).
 * Es una página autocontenida: no usa el header/footer del proyecto porque el
 * usuario todavía no está autenticado. Incluye su propio CSS inline.
 */
#include "CONFIG.h"
#include "VERSION.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "html_template.h"

const char* html_template__login =
"<!DOCTYPE html>"
"<html lang='es-ES'>"
"<head>"
"<meta charset='UTF-8'>"
"<meta name='viewport' content='width=device-width, initial-scale=1'>"
"<link rel='icon' href=\"" VPS_ASSETS("/images/favicon.ico") "\">"
"<link rel='stylesheet' href=\"" VPS_CSS("/login.css") "\">"
"<title>Acceso - DomoEnchufes</title>"
"</head>"
"<body>"
"<div id='login-root'></div>"
"<script>"
"window.LOGIN_MODEL = { error: `%ERROR%`, redirect: `%REDIRECT%` };"
"</script>"
"<script src='" VPS_JS("/login.template.js") "'></script>"
"<script src='" VPS_JS("/login.js") "'></script>"
"<script>"
"if (typeof loginRender === 'function') {"
"loginRender(window.LOGIN_MODEL);"
"} else {"
"document.getElementById('login-root').innerHTML = "
"\"<div class='login-error'>No se pudo cargar login.js desde /assets.</div>\";"
"}"
"</script>"
"</body>"
"</html>";

#endif  // CONFIG_COMPILE_WITH_NETWORK
