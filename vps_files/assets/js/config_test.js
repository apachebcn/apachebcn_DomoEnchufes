/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configTestRender() {
    sb('btn_config_test');

    var template = typeof window.CONFIG_TEST_TEMPLATE === 'string' ?
        window.CONFIG_TEST_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>No se pudo cargar config_test.template.js desde /assets.</div>");
        return;
    }

    renderPageContent(expandTemplateScripts(template));
}

function configTestRunLeds() {
    r('/webserver_api?action=test_leds', 1, 1);
}

function configTestRunRelays() {
    r('/webserver_api?action=test_relays', 1, 1);
}
