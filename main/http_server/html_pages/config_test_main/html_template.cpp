/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#include "VERSION.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "html_template.h"

const char* html_template__config_test_main =
"<script>window.HW_CFG_URL = '" VPS_ASSETS("/cfg/config_test_main.cfg") "';</script>\n"
"<script src='" VPS_JS("/hw_status.js") "'></script>\n"
"<script src='" VPS_JS("/config_test_main.template.js") "'></script>\n"
"<script src='" VPS_JS("/config_test_main.js") "'></script>\n"
"<script>\n"
"if (typeof configTestMainRender === 'function') {\n"
"  configTestMainRender();\n"
"} else {\n"
"  renderPageContent(`<div class='flash-message error flash-visible'>No se pudo cargar config_test_main.js desde /assets.</div>`);\n"
"}\n"
"</script>\n";

#endif  // CONFIG_COMPILE_WITH_NETWORK
