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

const char* html_template__config_info = 
"<script>"
"window.CONFIG_INFO_MODEL = {"
"  versionTitle: `%VERSION_TITLE%`,"
"  email: `%EMAIL%`,"
"  uptime: `%UPTIME%`,"
"  localTime: `%LOCAL_TIME%`,"
"  cfgId: `%C_50%`,"
"  cfgIdDatetime: `%C_51%`,"
"  mem: `%MEM%`,"
"  filesFirmware: `%FILES_FIRMWARE%`,"
"  filesAssets: `%FILES_ASSETS%`"
"};"
"</script>"
"<script src='" VPS_JS("/config_info.template.js") "'></script>"
"<script src='" VPS_JS("/config_info.js") "'></script>"
"<script>"
"if (typeof configInfoRender === 'function') {"
"  configInfoRender(window.CONFIG_INFO_MODEL);"
"} else {"
"  renderPageContent(\"<div class='flash-message error flash-visible'>No se pudo cargar config_info.js desde /assets.</div>\");"
"}"
"</script>";


#endif  // CONFIG_COMPILE_WITH_NETWORK
