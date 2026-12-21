/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 *
 * Test de la placa interface (panel por RJ45): botones, LEDs y chips 165/595.
 */
window.CONFIG_TEST_INTERFACE_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<form class='SL' method='POST'>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>TEST PLACA INTERFACE{{INTERFACE_SECTION}}<span class='refresh-time' id='hw-updated-at'></span></div></div>" +
  "{{INTERFACE_CFG_ROW}}" +
  "<div class='hw-note'>CFG_INTERFACE_ENABLE:<br>" +
  "1 = placa interface conectada (botones y LEDs fisicos).<br>" +
  "0 = desconectada: los botones solo se manejan por web." +
  "<br>Se aplica al guardar, sin reiniciar.</div>" +
  "<a class='SL btn-action mb-2 bc-g test-menu-link' href='/config_test'>VOLVER A TESTS</a>" +
  "<button type='button' class='SL btn-action mb-2 bc-g' data-no-loading " +
  "  onclick='configTestInterfaceReboot()'>REINICIAR DISPOSITIVO</button>" +
  "<div id='hw-status' class='hw-status'>Cargando estado del hardware...</div>" +
  "<div class='hw-refresh-note'>Los valores se actualizan automáticamente cada 5 segundos.</div>" +
  "</div>" +
  "</form>";
