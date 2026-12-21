/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

// Interruptor de CFG_INTERFACE_ENABLE. Mismo patrón que cbSwitch() de
// config_buttons.js: hidden 0 + checkbox 1, así desmarcar guarda un 0.
// El campo va por NOMBRE (N_<variable>), así el id de configuración no importa.
function configTestInterfaceSwitch(on) {
    var name = 'N_CFG_INTERFACE_ENABLE';

    return "<input type='hidden' name='" + name + "' value='0'>" +
        "<label class='switch'>" +
        "<input type='checkbox' name='" + name + "' value='1' " + (on ? "CHECKED" : "") + ">" +
        "<span class='slider slider-green'></span>" +
        "</label>";
}

function configTestInterfaceCfgRow(model) {
    return "<div class='hw-cfg-row'>" +
        "<span class='hw-cfg-label'>Placa interface (panel RJ45)</span>" +
        configTestInterfaceSwitch(String(model && model.interfaceEnable) === '1') +
        "<button type='submit' class='SL btn-action hw-cfg-save'>GUARDAR</button>" +
        "</div>";
}

function configTestInterfaceSection() {
    var params = new URLSearchParams(window.location.search || '');
    var section = String(params.get('section') || 'outputs').toLowerCase();

    return (section === 'inputs') ? 'inputs' : 'outputs';
}

function configTestInterfaceRender() {
    sb('btn_config_test');

    // Los mapas de patas están en assets/cfg/config_test_interface.cfg
    hwLoadCfg(window.HW_CFG_URL, configTestInterfaceRenderPage);
}

function configTestInterfaceRenderPage() {
    var template = typeof window.CONFIG_TEST_INTERFACE_TEMPLATE === 'string' ?
        window.CONFIG_TEST_INTERFACE_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>No se pudo cargar config_test_interface.template.js desde /assets.</div>");
        return;
    }

    var model = window.CONFIG_TEST_INTERFACE_MODEL || {};
    var section = configTestInterfaceSection();

    var html = expandTemplateScripts(template)
        .split('{{INTERFACE_CFG_ROW}}').join(configTestInterfaceCfgRow(model))
        .split('{{INTERFACE_SECTION}}').join(' - ' + section.toUpperCase());

    renderPageContent(html);

    // Conservar la sección al guardar el formulario (POST)
    var form = document.querySelector('#page-root form.SL');
    if (form) {
        form.action = window.location.pathname + window.location.search;
    }

    configTestInterfaceRefresh();
    hwStartAutoRefresh(configTestInterfaceRefresh);
}

function configTestInterfaceReboot() {
    if (!confirm('¿Reiniciar el dispositivo para aplicar el cambio?')) return;
    r('/webserver_api?action=reboot', 1, 1);
}

function configTestInterfaceRefresh(auto) {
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

        // panelReady es el estado del bus ahora mismo; se aplica al guardar, así
        // que debería coincidir con la config salvo que el hardware no responda.
        var panelOk = !!model.panelReady;
        var cfgEnabled = String((window.CONFIG_TEST_INTERFACE_MODEL || {}).interfaceEnable) === '1';

        var stateText;
        var noPanel;
        if (!cfgEnabled) {
            stateText = "<span class='hw-off'>desactivada (CFG_INTERFACE_ENABLE = 0)</span>";
            noPanel = hwNote('Sin placa interface (CFG_INTERFACE_ENABLE = 0): no existe esta cadena de chips.');
        } else if (panelOk) {
            stateText = "<span class='hw-on'>conectada</span>";
            noPanel = hwNote('Placa interface no inicializada.');
        } else {
            stateText = "<span class='hw-off'>activada en la configuracion, pero el bus no esta inicializado</span>";
            noPanel = hwNote('Placa interface activada (CFG_INTERFACE_ENABLE = 1) pero el bus no esta ' +
                'inicializado: vuelve a guardar o reinicia el dispositivo.');
        }

        var html = '';
        var chips165 = model.chips165 || [];
        var chips595 = model.chips595Panel || [];
        var section = configTestInterfaceSection();

        html += hwNote('Placa interface 165/595: ' + stateText +
            ' · Nivel lógico alto: ' + hwVolts(model.logicVolts));

        if (section === 'inputs') {
            html += hwSection('SERIALIZER CHIPS 165 · BOTONES (botón a 3,3 V, pull-down a GND)',
                chips165.length ?
                    hwChipsTables(chips165, 'button', HW_PIN_NAMES_165, '165', model) +
                    hwDipDrawings(chips165, 'button', '165', model) :
                    noPanel);
        } else {
            html += hwSection('SERIALIZER CHIPS 595 · LEDS (LED a 3,3 V, pull-down a GND)',
                chips595.length ?
                    hwChipsTables(chips595, 'led', null, '595', model) + hwDipDrawings(chips595, 'led', '595', model) :
                    noPanel);
        }

        hwSetHtml(box, html);
        hwAutoRefreshSuccess();
    });
}
