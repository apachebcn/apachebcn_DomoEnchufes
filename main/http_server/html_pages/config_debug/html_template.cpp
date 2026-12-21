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

const char* html_template__config_log =
"<script>"
"window.CONFIG_DEBUG_MODEL = {"
"  logger: {"
"    c10000: `%C_10000%`, c10010: `%C_10010%`,"
"    c10020: `%C_10020%`, c10030: `%C_10030%`, c10040: `%C_10040%`,"
"    c10050: `%C_10050%`, c10060: `%C_10060%`, c10070: `%C_10070%`,"
"    c10080: `%C_10080%`, c10090: `%C_10090%`, c10100: `%C_10100%`,"
"    c10110: `%C_10110%`, c10120: `%C_10120%`, c10130: `%C_10130%`,"
"    c10140: `%C_10140%`"
"  },"
"  inhibitRelays: `%C_10015%`"
"};"
"</script>"
"<script src='" VPS_JS("/config_debug.template.js") "'></script>"
"<script src='" VPS_JS("/config_debug.js") "'></script>"
"<script>"
"if (typeof configDebugRender === 'function') {"
"  configDebugRender(window.CONFIG_DEBUG_MODEL);"
"} else {"
"  renderPageContent(\"<div class='flash-message error flash-visible'>No se pudo cargar config_debug.js desde /assets.</div>\");"
"}"
"</script>";

#endif // CONFIG_COMPILE_WITH_NETWORK
