/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configTestMainRender() {
    sb('btn_config_test');

    // Los mapas de patas están en assets/cfg/config_test_main.cfg
    hwLoadCfg(window.HW_CFG_URL, configTestMainRenderPage);
}

function configTestMainRenderPage() {
    var template = typeof window.CONFIG_TEST_MAIN_TEMPLATE === 'string' ?
        window.CONFIG_TEST_MAIN_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>No se pudo cargar config_test_main.template.js desde /assets.</div>");
        return;
    }

    renderPageContent(expandTemplateScripts(template));
    configTestMainRefresh();
    hwStartAutoRefresh(configTestMainRefresh);
}

function configTestMainRefresh(auto) {
    return hwFetchStatus(function (model) {
        var box = document.getElementById('hw-status');

        if (!box) {
            return;
        }

        if (!model) {
            if (!auto) {
                hwSetHtml(box, hwStatusError());
            }
            hwAutoRefreshFailure();
            return;
        }

        var html = '';

        html += hwSection('LEDS DE ESTADO (GPIO)', hwStatusLedsTable(model.statusLeds || []));

        var chips = hwRelayChips(model);
        html += hwSection('SERIALIZER CHIP 595 · RELÉS (placa main)',
            chips.length ?
                hwChipsTables(chips, 'relay', null, '595', model) +
                hwDipDrawings(chips, 'relay', 'relay595', model) :
                hwNote('Chips 595 de relés no listos.'));

        hwSetHtml(box, html);
        hwAutoRefreshSuccess();
    });
}
