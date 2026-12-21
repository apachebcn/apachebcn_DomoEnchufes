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

const char* html_template__config_firmware =
"<script>"
"window.CONFIG_FIRMWARE_MODEL = {"
"  version: `%VERSION%`,"
"  otaUrl: `%OTA_URL%`,"
"  c185: `%C_185%`"
"};"
"</script>"
"<script src='" VPS_JS("/config_firmware.template.js") "'></script>"
"<script src='" VPS_JS("/config_firmware.js") "'></script>"
"<script>"
"if (typeof configFirmwareRender === 'function') {"
"  configFirmwareRender(window.CONFIG_FIRMWARE_MODEL);"
"} else {"
"  renderPageContent(\"<div class='flash-message error flash-visible'>No se pudo cargar config_firmware.js desde /assets.</div>\");"
"}"
"</script>";

#endif
