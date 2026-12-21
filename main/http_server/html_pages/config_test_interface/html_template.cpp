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

const char* html_template__config_test_interface =
"<script>\n"
"window.HW_CFG_URL = '" VPS_ASSETS("/cfg/config_test_interface.cfg") "';\n"
"window.CONFIG_TEST_INTERFACE_MODEL = {\n"
"  interfaceEnable: `%INTERFACE_ENABLE%`\n"
"};\n"
"</script>\n"
"<script src='" VPS_JS("/hw_status.js") "'></script>\n"
"<script src='" VPS_JS("/config_test_interface.template.js") "'></script>\n"
"<script src='" VPS_JS("/config_test_interface.js") "'></script>\n"
"<script>\n"
"if (typeof configTestInterfaceRender === 'function') {\n"
"  configTestInterfaceRender();\n"
"} else {\n"
"  renderPageContent(`<div class='flash-message error flash-visible'>No se pudo cargar config_test_interface.js desde /assets.</div>`);\n"
"}\n"
"</script>\n";

#endif  // CONFIG_COMPILE_WITH_NETWORK
