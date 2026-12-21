/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

function configDebugRender(model) {
    sb("btn_config_log");

    var data = model || {};
    var logger = data.logger || {};
    var template = (typeof window.CONFIG_DEBUG_TEMPLATE === "string") ? window.CONFIG_DEBUG_TEMPLATE : "";

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>" +
            "No se pudo cargar config_debug.template.js desde /assets.</div>");
        return;
    }

    var loggerRows = "";
    loggerRows += loggerScriptRow("ESP32 General", "C_10000", logger.c10000);
    loggerRows += loggerScriptRow("Red", "C_10010", logger.c10010);

    var buttonLoggerRows = "";
    for (var n = 1; n <= DEBUG_BUTTONS_TOTAL; n++) {
        var cfgId = 10020 + (n - 1) * 10;   // CFG_LOG_LEVEL_BTN1 = 10020 ... BTN13 = 10140
        var label = (n === DEBUG_BUTTONS_TOTAL) ? "SWOFF" : ("Botón " + n);
        buttonLoggerRows += loggerScriptRow(label, "C_" + cfgId, logger["c" + cfgId]);
    }

    var tokens = {
        LOGGER_ROWS: loggerRows,
        BUTTON_LOGGER_ROWS: buttonLoggerRows,
        INHIBIT_RELAYS: configDebugInhibitRow(data.inhibitRelays)
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split("{{" + key + "}}").join(String(tokens[key]));
    }, template);

    renderPageContent(expandTemplateScripts(html));
    configDebugBindEvents();
}

// Niveles de CFG_LOG_LEVEL_* (0 = ninguno ... 4 = debug), en el mismo orden que
// las columnas de la tabla MODULE LOGS del template. El color es el que toma el
// switch cuando está activado.
var DEBUG_LOG_LEVELS = [
    { label: 'none', value: 0, color: 'slider-gray' },
    { label: 'error', value: 1, color: 'slider-red' },
    { label: 'warning', value: 2, color: 'slider-green' },
    { label: 'info', value: 3, color: 'slider-blue' },
    { label: 'debug', value: 4, color: 'slider-violet' }
];

// Botones con nivel de log propio: CFG_LOG_LEVEL_BTN1..BTN12 + BTN13 (SWOFF).
// Con cualquier botón en "debug" se ven además las trazas de los buses
// (tags SHIFTBUS y RELAYS), impresas una sola vez por cambio.
var DEBUG_BUTTONS_TOTAL = 13;

// Switch de un nivel: checkbox sin name (no se envía) + el campo oculto de la fila
function loggerSwitch(cfgName, level, color, checked) {
    return "<td class='tdc'>" +
        "<label class='switch'>" +
        "<input type='checkbox' data-cfg='" + cfgName + "' data-level='" + level + "'" +
        (checked ? " checked" : "") + ">" +
        "<span class='slider " + color + "'></span>" +
        "</label>" +
        "</td>";
}

// Campo oculto de la fila: es el que viaja en el POST con el nivel elegido
function loggerHidden(cfgName, level) {
    return "<input type='hidden' id='hid_" + cfgName + "' name='" + cfgName + "' value='" + level + "'>";
}

// Pruebas: con CFG_INHIBITE_RELAYS = 1 los relés no conmutan, pero el resto
// (LEDs, web, estados de los enchufes) se comporta como si estuvieran activos.
function configDebugInhibitRow(value) {
    var on = String(value) === '1';
    var cfgName = 'N_CFG_INHIBITE_RELAYS';   // por nombre: el id de configuración no importa

    // Los campos van asociados al formulario de la página (id dbgCfgForm), que es
    // el que se envía con el botón GUARDAR: así este widget y los niveles de log
    // viajan en el mismo POST y no se pierde lo que se haya cambiado en el otro.
    return "<div class='dbg-inhibit'>" +
        "<span class='dbg-inhibit-label'>Inhibir Relés</span>" +
        "<input type='hidden' form='dbgCfgForm' name='" + cfgName + "' value='0'>" +
        "<label class='switch'>" +
        "<input type='checkbox' form='dbgCfgForm' name='" + cfgName + "' value='1'" + (on ? " checked" : "") + ">" +
        "<span class='slider slider-green'></span>" +
        "</label>" +
        "<button type='submit' form='dbgCfgForm' class='btn-action bc-g'>GUARDAR</button>" +
        "</div>" +
        "<div class='dbg-inhibit-note'>Inhibir mantendrá todos los relés apagados, mientras todo lo demás funciona con normalidad.<br>" +
        "Es para hacer testings sin que los enchufes se activen.</div>";
}

// Fila de la tabla MODULE LOGS: nombre del módulo + un switch por nivel de log
function loggerScriptRow(label, cfgName, value) {
    var level = parseInt(value, 10);
    if (isNaN(level) || level < 0 || level >= DEBUG_LOG_LEVELS.length) level = 0;

    var html = "<tr><td class='b'>" + label + "</td>" + loggerHidden(cfgName, level);

    for (var i = 0; i < DEBUG_LOG_LEVELS.length; i++) {
        var item = DEBUG_LOG_LEVELS[i];
        html += loggerSwitch(cfgName, item.value, item.color, item.value === level);
    }
    return html + "</tr>";
}

// Un switch activado sustituye al que hubiera; volver a pulsar el nivel activo
// lo apaga (nivel 0), así no hace falta ir al switch de "Ninguno" para apagarlo.
function configDebugSelectLevel(input) {
    var cfgName = input.getAttribute('data-cfg');
    var level = parseInt(input.getAttribute('data-level'), 10);
    var hidden = document.getElementById('hid_' + cfgName);
    if (!hidden || isNaN(level)) return;

    var current = parseInt(hidden.value, 10);
    var target = (level !== 0 && level === current) ? 0 : level;

    hidden.value = target;

    var switches = document.querySelectorAll("input[data-cfg='" + cfgName + "']");
    for (var i = 0; i < switches.length; i++) {
        switches[i].checked = (parseInt(switches[i].getAttribute('data-level'), 10) === target);
    }
}

// Los eventos se enganchan por JS (addEventListener como en config_buttons), no
// con onclick inline: así funcionan aunque el navegador bloquee esos handlers.
function configDebugBindEvents() {
    var root = document.getElementById('page-root');
    if (!root) return;

    root.querySelectorAll('input[data-cfg]').forEach(function (input) {
        input.addEventListener('click', function () { configDebugSelectLevel(input); });
    });
}

function r1() {
    if (!confirm('¿Borrar TODA la configuración? Esta acción no se puede deshacer.')) return;
    r('/webserver_api?action=clear_config', 1, 1);
}

function r2() {
    if (!confirm('¿Borrar la configuración manteniendo los datos de red?')) return;
    r('/webserver_api?action=clear_config_no_network', 1, 1);
}

function r3() {
    if (!confirm('¿Reiniciar el dispositivo?')) return;
    r('/webserver_api?action=reboot', 1, 1);
}
