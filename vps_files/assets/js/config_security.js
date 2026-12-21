/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configSecurityRender(model) {
    sb('btn_config_security');

    var data = model || {};
    var template = typeof window.CONFIG_SECURITY_TEMPLATE === 'string' ?
        window.CONFIG_SECURITY_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_security.template.js desde /assets.</div>");
        return;
    }

    var html = template
        .split('{{APIKEY}}').join(safeCfgSec(data.c190))
        .split('{{C190}}').join(safeCfgSec(data.c190))
        .split('{{C310}}').join(safeCfgSec(data.c310))
        .split('{{C320}}').join(safeCfgSec(data.c320));

    renderPageContent(expandTemplateScripts(html));
}

function safeCfgSec(value) {
    if (value === undefined || value === null) return '';
    return String(value);
}

