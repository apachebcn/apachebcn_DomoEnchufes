/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_TEST_TEMPLATE = "" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>Tests Hardware</div></div>" +
  "<button type='button' class='SL btn-action mb-2 bc-g' onclick='configTestRunLeds()'>TESTEAR LEDS</button><br>" +
  "<button type='button' class='SL btn-action mb-2 bc-g' onclick='configTestRunRelays()'>TESTEAR RELÉS</button><br>" +
  "<a class='SL btn-action mb-2 bc-g test-menu-link' href='/config_test_main'>TEST PLACA MAIN</a><br>" +
  "<a class='SL btn-action mb-2 bc-g test-menu-link' href='/config_test_interface?section=inputs'>TEST PLACA INTERFACE - INPUTS</a><br>" +
  "<a class='SL btn-action mb-2 bc-g test-menu-link' href='/config_test_interface?section=outputs'>TEST PLACA INTERFACE - OUTPUTS</a>" +
  "</div>";
