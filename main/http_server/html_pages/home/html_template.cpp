/**
 * @file        html_template.cpp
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

#include "html_template.h"

const char* html_template__home =
"<script>\n"
"window.HOME_MODEL = {\n"
"  title: `%TITLE%`,\n"
"  buttons: %BUTTONS_JSON%\n"
"};\n"
"</script>\n"
"<script src='" VPS_JS("/home.template.js") "'></script>\n"
"<script src='" VPS_JS("/home.js") "'></script>\n"
"<script>\n"
"if (typeof homeRender === 'function') {\n"
"  homeRender(window.HOME_MODEL);\n"
"} else {\n"
"  renderPageContent(`<div class='error-badge'>No se pudo cargar home.js desde /assets.</div>`);\n"
"}\n"
"</script>\n";

#endif  // CONFIG_COMPILE_WITH_NETWORK
