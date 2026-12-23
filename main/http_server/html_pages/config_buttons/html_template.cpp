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

const char* html_template__config_buttons =
"<script>\n"
"window.CONFIG_BUTTONS_MODEL = {\n"
"  buttons: %BUTTONS_JSON%,\n"
"  beepOnButton: `%BEEP_ON_BUTTON%`,\n"
"  beepOnBoot: `%BEEP_ON_BOOT%`,\n"
"  buttonOffKeepOn: `%BUTTON_OFF_KEEP_ON%`\n"
"};\n"
"</script>\n"
"<script src='" VPS_JS("/config_buttons.template.js") "'></script>\n"
"<script src='" VPS_JS("/config_buttons.js") "'></script>\n"
"<script>\n"
"if (typeof configButtonsRender === 'function') {\n"
"  configButtonsRender(window.CONFIG_BUTTONS_MODEL);\n"
"} else {\n"
"  renderPageContent(`<div class='flash-message error flash-visible'>No se pudo cargar config_buttons.js desde /assets.</div>`);\n"
"}\n"
"</script>\n";

#endif  // CONFIG_COMPILE_WITH_NETWORK
