/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configInfoRender(model) {
    sb('btn_config_info');

    var data = model || {};
    var template = typeof window.CONFIG_INFO_TEMPLATE === 'string' ?
        window.CONFIG_INFO_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_info.template.js desde /assets.</div>");
        return;
    }

    var tokens = {
        VERSION_TITLE: safeCfgValue(data.versionTitle),
        EMAIL: safeCfgValue(data.email),
        UPTIME: safeCfgValue(data.uptime),
        LOCAL_TIME: safeCfgValue(data.localTime),
        CFG_ID: safeCfgValue(data.cfgId),
        CFG_DATE: safeCfgValue(data.cfgIdDatetime),
        MEM: safeCfgValue(data.mem),
        FILES_FIRMWARE: safeCfgValue(data.filesFirmware),
        FILES_ASSETS: safeCfgValue(data.filesAssets)
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split('{{' + key + '}}').join(String(tokens[key]));
    }, template);

    renderPageContent(html);
}

function safeCfgValue(value, fallback) {
    if (value === undefined || value === null) {
        return fallback !== undefined ? fallback : '';
    }
    return String(value);
}
