/*
 * Gestor de enchufes por WiFi
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

var CB_DAYS_LABELS = ['L', 'M', 'X', 'J', 'V', 'S', 'D'];
var CB_BUTTON_LABELS = ['1', '2', '3', '4', '5', '6', '7', '8', '9', '10', '11', '12'];

// Escapa un texto para usarlo dentro de un atributo HTML
function cbAttr(value) {
    return String(value === undefined || value === null ? '' : value)
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;')
        .replace(/'/g, '&#39;');
}

// Normaliza una cadena de bits: sólo '0'/'1', longitud exacta y relleno a la derecha
function cbBits(value, len) {
    var v = '';
    var src = String(value === undefined || value === null ? '' : value);
    for (var i = 0; i < src.length && v.length < len; i++) {
        v += src.charAt(i) === '1' ? '1' : '0';
    }
    while (v.length < len) v += '0';
    return v;
}

// Campo oculto con el valor de los toggles (días o botones) en formato bit-string.
// Los toggles son <button type='button'> para no enviar valores al formulario.
function cbHidden(cfgName, value, len) {
    return "<input type='hidden' id='hid_" + cfgName + "' name='" + cfgName + "' value='" + cbBits(value, len) + "'>";
}

function cbToggle(cfgName, index, on, label, len, title, extraClass) {
    return "<button type='button' class='cb-bit" + (on ? " cb-bit-on" : "") +
        (extraClass ? " " + extraClass : "") + "'" +
        " id='bit_" + cfgName + "_" + index + "'" +
        " data-cfg='" + cfgName + "' data-idx='" + index + "' data-len='" + len + "'" +
        " title='" + title + "'>" + label + "</button>";
}

function cbToggles(cfgName, value, len, labels, title, extraClass) {
    var v = cbBits(value, len);

    var html = "<div class='cb-bits' id='bits_" + cfgName + "'>";
    for (var i = 0; i < len; i++) {
        html += cbToggle(cfgName, i, v.charAt(i) === '1', labels[i], len, title, extraClass);
    }
    html += "</div>" + cbHidden(cfgName, v, len);
    return html;
}

// Conmuta un bit y actualiza el campo oculto correspondiente
function cbFlip(btn) {
    var cfgName = btn.getAttribute('data-cfg');
    var idx = parseInt(btn.getAttribute('data-idx'), 10);
    var len = parseInt(btn.getAttribute('data-len'), 10);
    var hidden = document.getElementById('hid_' + cfgName);
    if (!hidden) return;

    var v = cbBits(hidden.value, len);
    var bit = v.charAt(idx) === '1' ? '0' : '1';
    hidden.value = v.substring(0, idx) + bit + v.substring(idx + 1);

    if (bit === '1') btn.classList.add('cb-bit-on');
    else btn.classList.remove('cb-bit-on');
}

// Interruptor on/off de una variable BOOLEAN.
// Nativo (sin JS): el hidden envía "0" y, si está marcado, el checkbox añade "1"
// después; el servidor se queda con el último valor de cada clave.
function cbSwitch(cfgName, on, color) {
    return "<div class='hhh'>C:" + cfgName + "</div>" +
        "<input type='hidden' name='" + cfgName + "' value='0'>" +
        "<label class='switch'>" +
        "<input type='checkbox' name='" + cfgName + "' value='1' " + (on ? "CHECKED" : "") + ">" +
        "<span class='slider slider-" + color + "'></span>" +
        "</label>";
}

// Fila de ajuste global del zumbador. El campo va por NOMBRE
// (N_<variable>), así el id de configuración no importa.
function cbBeepRow(label, cfgName, on) {
    return "<div class='cb-global-row'>" +
        "<span class='cb-global-label'>" + label + "</span>" +
        cbSwitch(cfgName, on, 'green') +
        "</div>";
}

// Los eventos se enganchan por JS (addEventListener), no con atributos onclick/onchange:
// así funcionan aunque el navegador bloquee los handlers inline.
function cbBindEvents() {
    var root = document.getElementById('page-root');
    if (!root) return;

    root.querySelectorAll('button.cb-bit').forEach(function (button) {
        button.addEventListener('click', function () { cbFlip(button); });
    });
}

// Celda de temporizador: switch de activación + días + hora, apilados en vertical
function cbTimerCell(enCfg, daysCfg, timeCfg, en, days, time, color) {
    return "<td class='tdc'>" +
        "<div class='cb-stack'>" +
        cbSwitch(enCfg, en, color) +
        cbToggles(daysCfg, days, 7, CB_DAYS_LABELS, 'Día activo') +
        "<input class='cb-time' type='time' name='" + timeCfg + "' value='" + cbAttr(time) + "'>" +
        "</div>" +
        "</td>";
}

function cbButtonRow(b) {
    var n = b.n;
    var base = 1000 + (n - 1) * 100;

    var html = "<tr>" +
        "<td class='tdc b'>" + n + "</td>" +
        "<td class='tdc'>" + cbSwitch('C_' + base, b.en, 'green') + "</td>" +
        "<td>" + cr_t('C_' + (base + 10), cbAttr(b.name), 'text200', 0) + "</td>" +
        "<td class='tdc'>" + cbToggles('C_' + (base + 20), b.prop, 12, CB_BUTTON_LABELS, 'Botón a encender') + "</td>" +
        cbTimerCell('C_' + (base + 30), 'C_' + (base + 40), 'C_' + (base + 50), b.tonEn, b.tonDays, b.tonTime, 'lightgreen') +
        cbTimerCell('C_' + (base + 60), 'C_' + (base + 70), 'C_' + (base + 80), b.toffEn, b.toffDays, b.toffTime, 'red') +
        "</tr>";

    return html;
}

function configButtonsRender(model) {
    sb('btn_config_buttons');

    var data = model || {};
    var buttons = data.buttons || [];
    var template = (typeof window.CONFIG_BUTTONS_TEMPLATE === 'string') ?
        window.CONFIG_BUTTONS_TEMPLATE :
        '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_buttons.template.js desde /assets.</div>");
        return;
    }

    var rows = '';
    for (var i = 0; i < buttons.length; i++) {
        rows += cbButtonRow(buttons[i]);
    }

    var keepOn = cbBits(data.buttonOffKeepOn, 12);

    var tokens = {
        BUTTON_ROWS: rows,
        BEEP_ON_BUTTON_ROW: cbBeepRow('Pitido del panel al pulsar un botón', 'N_CFG_BEEP_ON_BUTTON', String(data.beepOnButton) === '1'),
        BEEP_ON_BOOT_ROW: cbBeepRow('Pitido del zumbador al arrancar', 'N_CFG_BEEP_ON_BOOT', String(data.beepOnBoot) === '1'),
        BUTTON_OFF_KEEP_ON_ROW: cbToggles('N_CFG_BUTTON_OFF_KEEP_ON', keepOn, 12, CB_BUTTON_LABELS, 'Mantener encendido', 'cb-bit-red')
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split('{{' + key + '}}').join(String(tokens[key]));
    }, template);

    renderPageContent(expandTemplateScripts(html));
    cbBindEvents();
}
