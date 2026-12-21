/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configFirmwareRender(model) {
    sb('btn_config_firmware');

    var data = model || {};
    var template = typeof window.CONFIG_FIRMWARE_TEMPLATE === 'string' ?
        window.CONFIG_FIRMWARE_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_firmware.template.js desde /assets.</div>");
        return;
    }

    var tokens = {
        VERSION: safeCfgVal(data.version),
        OTA_URL: safeCfgVal(data.otaUrl),
        C185: safeCfgVal(data.c185)
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split('{{' + key + '}}').join(String(tokens[key]));
    }, template);

    renderPageContent(expandTemplateScripts(html));
}

function consultaOtaVersion() {
    r('/webserver_api?action=ota_version', 1, 1);
}

function OtaUpdate() {
    r('/webserver_api?action=ota_update', 1, 1);
    window.location.href = '/config_firmware_downloading';
}

function safeCfgVal(value) {
    if (value === undefined || value === null) return '';
    return String(value);
}

