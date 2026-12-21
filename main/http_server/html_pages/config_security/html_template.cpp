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

#include "html_template.h"

const char* html_template__config_security =
"<script>"
"window.CONFIG_SECURITY_MODEL = {"
"c190:`%C_190%`,"
"c310:`%C_310%`,"
"c320:`%C_320%`"
"};"
"</script>"
"<script src='" VPS_JS("/config_security.template.js") "'></script>"
"<script src='" VPS_JS("/config_security.js") "'></script>"
"<script>"
"if (typeof configSecurityRender === 'function'){"
"configSecurityRender(window.CONFIG_SECURITY_MODEL);"
"} else {"
"  renderPageContent(\"<div class='flash-message error flash-visible'>No se pudo cargar config_security.js desde /assets.</div>\");"
"}"
"</script>";

#endif 
