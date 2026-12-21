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

const char* html_template__config_network =
"<script>"
"window.CONFIG_NETWORK_MODEL = {"
"  c130: `%C_130%`,"
"  c140: `%C_140%`,"
"  c150: `%C_150%`,"
"  c160: `%C_160%`,"
"  c170: `%C_170%`,"
"  c180: `%C_180%`,"
"  c181: `%C_181%`,"
"  c182: `%C_182%`,"
"  c183: `%C_183%`,"
"  c184: `%C_184%`,"
"  c185: `%C_185%`,"
"  ntpStatus: `%NTP_STATUS%`,"
"  ntpTime: `%NTP_TIME%`,"
"  wi: `%WI%`"
"};"
"</script>"
"<script src='" VPS_JS("/config_network.template.js") "'></script>"
"<script src='" VPS_JS("/config_network.js") "'></script>"
"<script>"
"if (typeof configNetworkRender === 'function') {"
"  configNetworkRender(window.CONFIG_NETWORK_MODEL);"
"} else {"
"  renderPageContent(\"<div class='flash-message error flash-visible'>No se pudo cargar config_network.js desde /assets.</div>\");"
"}"
"</script>";

#endif  // CONFIG_COMPILE_WITH_NETWORK
