/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 *
 * Helpers compartidos por las páginas de test de hardware
 * (config_test_main y config_test_interface): piden el estado a
 * /webserver_api?action=hw_status y pintan tablas de patas con su voltaje.
 */

function hwEsc(text) {
    return String(text === undefined || text === null ? '' : text)
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;')
        .replace(/'/g, '&#39;');
}

function hwVolts(volts) {
    return (Number(volts) > 0) ? '3,3 V' : '0 V';
}

function hwLevelClass(level) {
    return Number(level) ? 'hw-high' : 'hw-low';
}

function hwBool(value, textOn, textOff) {
    return value ?
        "<span class='hw-on'>" + textOn + "</span>" :
        "<span class='hw-off'>" + textOff + "</span>";
}

function hwNote(text) {
    return "<div class='hw-note'>" + text + "</div>";
}

function hwSection(title, body) {
    return "<div class='hw-section'>" +
        "<div class='hw-section-title'>" + title + "</div>" +
        body +
        "</div>";
}

// Asignación de una pata con los nombres internos ya legibles
function hwPinLabel(pin, labelKey) {
    var label = pin[labelKey] || '-';
    if (label == "LED 13") label = "LED WIFI";
    return hwEsc(label);
}

// Número del dispositivo que cuelga de la pata (led o botón); '-' si no tiene
function hwDeviceNum(pin, labelKey) {
    var match = String(pin[labelKey] || '').match(/(\d+)/);
    return match ? match[1] : '-';
}

// Pata física de cada bit del 165 (A..H) y de cada salida del 595 (QA..QH)
var HW_PINNUM_165 = [11, 12, 13, 14, 3, 4, 5, 6];
var HW_PINNUM_595 = { QA: 15, QB: 1, QC: 2, QD: 3, QE: 4, QF: 5, QG: 6, QH: 7 };

// Número de pata física del chip (1..16) según el nombre de pata y el bit
function hwPinNumber(pin) {
    var name = String(pin.pin || '');

    if (HW_PINNUM_595[name] !== undefined) {
        return HW_PINNUM_595[name];
    }

    var bit = Number(pin.bit);

    return (bit >= 0 && bit < 8) ? HW_PINNUM_165[bit] : '-';
}

// ===================== Configuración de chips =====================
// Los mapas de patas viven en assets/cfg/<página>.cfg (JSON):
//   config_test_interface.cfg -> HW_DIP_165_1/2, HW_DIP_595_1/2
//   config_test_main.cfg      -> HW_DIP_595_RELAY_1/2
// La página los carga antes de pintar con hwLoadCfg(url, callback).
var hwCfg = {};

// Base de los assets: la del propio hw_status.js (<.../assets/js/hw_status.js>)
var hwAssetsBase = (function () {
    var src = (document.currentScript && document.currentScript.src) || '';
    var match = src.match(/^(.*\/)js\/[^\/]+(\?.*)?$/);

    return match ? match[1] : '';
})();

// URL del .cfg: la que inyecta el firmware o assets/cfg/<página>.cfg
function hwCfgUrl() {
    if (window.HW_CFG_URL) {
        return window.HW_CFG_URL;
    }

    var path = String(location.pathname || '').replace(/\/+$/, '');
    var page = (path.substring(path.lastIndexOf('/') + 1) || 'home').replace(/\.[a-z0-9]+$/i, '');

    return hwAssetsBase + 'cfg/' + page + '.cfg';
}

function hwLoadCfg(url, callback) {
    url = url || hwCfgUrl();

    if (hwCfg[url]) {
        callback();
        return;
    }

    // Se carga como <script>: los assets viven en el VPS y un fetch fallaría por CORS
    var script = document.createElement('script');
    script.src = url;
    script.onload = function () {
        hwCfg[url] = window.HW_CHIP_MAPS || {};
        callback();
    };
    script.onerror = function () {
        console.error('hwLoadCfg: no se pudo cargar ' + url);
        callback();
    };

    document.head.appendChild(script);
}

// Mapa de patas de un chip: kind = '165' | '595' | 'relay', index 0 = primer chip
function hwChipDefs(kind, index) {
    var cfg = hwCfg[hwCfgUrl()] || {};
    var name;

    if (kind === 'relay') {
        name = 'HW_DIP_595_RELAY_' + (index + 1);
    } else {
        name = 'HW_DIP_' + kind + '_' + (index + 1);
    }

    return cfg[name] || [];
}

// Definición (del .cfg de la página) que corresponde a una pata
function hwPinDef(pin, defs) {
    for (var i = 0; i < (defs || []).length; i++) {
        if (defs[i].name === pin.pin) {
            return defs[i];
        }
    }

    return null;
}

// Bit de la cadena: posición de la pata en su chip (A..H / QA..QH) + 8 por chip
function hwChainBit(pin, baseBit) {
    var name = String(pin.pin || '');
    var idx = ('ABCDEFGH'.indexOf(name.length === 1 ? name : name.charAt(1)));

    return (idx >= 0) ? (baseBit + idx) : pin.bit;
}


// Nombre configurado del botón/relé nb ('' si no existe)
function hwPlugName(model, nb) {
    var list = (model && model.buttons) || [];

    if (nb === undefined || nb === null || Number(nb) < 1) {
        return '';
    }

    for (var i = 0; i < list.length; i++) {
        if (Number(list[i].n) === Number(nb)) {
            return list[i].name;
        }
    }

    return '';
}

// false si el botón nb está desactivado en la configuración (en = '0')
function hwPlugDisabled(model, nb) {
    var list = (model && model.buttons) || [];

    if (nb === undefined || nb === null || Number(nb) < 1) {
        return false;
    }

    for (var i = 0; i < list.length; i++) {
        if (Number(list[i].n) === Number(nb)) {
            // buttons_json manda en = '0'/'1'; hw_status manda enabled = true/false
            if (list[i].enabled !== undefined) {
                return list[i].enabled === false || String(list[i].enabled) === 'false';
            }

            return String(list[i].en) === '0';
        }
    }

    return false;
}

// Número de dispositivo de la pata. Se saca de lo que manda el firmware, que es
// lo mismo que enseña la página home: el nombre del botón (-> su n.º en la
// config) o la etiqueta "LED n". El nb del mapa estático es solo la reserva.
function hwNumDev(pin, labelKey, def, model) {
    var list = (model && model.buttons) || [];

    if (labelKey === 'led') {
        var led = String(pin.led || '').match(/^LED (\d+)$/);

        if (led) {
            return Number(led[1]);
        }
    }

    // Los relés no usan el nb del mapa de LEDs del panel
    if (labelKey === 'relay') {
        var relay = String(pin.relay || '').match(/^RELAY(\d+)$/);

        return relay ? Number(relay[1]) : null;
    }

    var name = pin[labelKey];
    var found = null;
    var matches = 0;

    for (var i = 0; i < list.length; i++) {
        if (list[i].name === name) {
            matches++;
            found = Number(list[i].n);
        }
    }

    if (matches === 1) {
        return found;
    }

    if (name === 'ButtonOff') {
        return -1;
    }

    return (def && def.nb !== undefined) ? Number(def.nb) : null;
}

// Texto de la asignación: los LEDs del panel se llaman "Led <nombre del botón>"
function hwPinText(pin, labelKey, def, model, numDev) {
    // El LED 13 es el testigo de WiFi, no el LED del botón 13 (ButtonOff)
    if (labelKey === 'led' && String(pin.led || '') === 'LED 13') {
        return hwPinLabel(pin, labelKey);
    }

    if (labelKey === 'led' && numDev !== null && numDev > 0) {
        var name = hwPlugName(model, numDev);

        if (name) {
            return hwEsc('Led ' + name);
        }
    }

    return hwPinLabel(pin, labelKey);
}

// Fila: n.º de dispositivo, asignación, n.º de pata, pata, bit, nivel y voltaje
function hwPinRow(pin, labelKey, pinName, pinNum, numDev, text, bit, disabled) {
    return "<tr" + (disabled ? " class='hw-disabled'" : "") + ">" +
        "<td class='hw-numdev'>" + numDev + "</td>" +
        "<td>" + text + "</td>" +
        "<td class='hw-pinnum'>" + hwEsc(pinNum) + "</td>" +
        "<td class='hw-pin'>" + hwEsc(pinName || pin.pin || '-') + "</td>" +
        "<td class='hw-bit'>" + hwEsc(bit) + "</td>" +
        "<td class='hw-level " + hwLevelClass(pin.level) + "'>" + (pin.level ? '1' : '0') + "</td>" +
        "<td class='hw-volts " + hwLevelClass(pin.level) + "'>" + hwVolts(pin.volts) + "</td>" +
        "</tr>";
}

function hwChipTable(chip, labelKey, pinNames, defs, model, baseBit) {
    var pins = (chip.pins || []).slice();
    var rows = '';

    if (!defs) defs = [];
    if (baseBit === undefined) baseBit = 0;

    for (var i = 0; i < pins.length; i++) {
        pins[i]._def = hwPinDef(pins[i], defs);
        pins[i]._pinNum = pins[i]._def ? pins[i]._def.n : hwPinNumber(pins[i]);
        pins[i]._bit = hwChainBit(pins[i], baseBit);
        pins[i]._nb = hwNumDev(pins[i], labelKey, pins[i]._def, model);
    }

    // Ordenada por nb (nº de botón/led); las patas sin dispositivo al final,
    // ordenadas por número de pata.
    pins.sort(function (a, b) {
        if (a._nb === null || b._nb === null) {
            if (a._nb !== b._nb) return (a._nb === null) ? 1 : -1;
        } else if (Number(a._nb) !== Number(b._nb)) {
            return Number(a._nb) - Number(b._nb);
        }

        var numA = Number(a._pinNum);
        var numB = Number(b._pinNum);

        return (isNaN(numA) ? 99 : numA) - (isNaN(numB) ? 99 : numB);
    });

    for (var k = 0; k < pins.length; k++) {
        rows += hwPinRow(pins[k], labelKey,
            pinNames ? pinNames[Number(pins[k].bit)] : null,
            pins[k]._pinNum,
            (pins[k]._nb === null) ? '-' : pins[k]._nb,
            hwPinText(pins[k], labelKey, pins[k]._def, model, pins[k]._nb),
            pins[k]._bit,
            hwPlugDisabled(model, pins[k]._nb));
    }

    return "<div class='hw-chip'>" +
        "<div class='hw-chip-title'>" + hwEsc(chip.name) + " · " + hwEsc(chip.byte) + "</div>" +
        "<table class='custom-table hw-table'>" +
        "<thead><tr><th>Num Btn</th><th>Asignación</th><th>Pin Num</th><th>Pin</th>" +
        "<th>Bit</th><th>Nivel</th><th>Voltaje</th></tr></thead>" +
        "<tbody>" + rows + "</tbody>" +
        "</table>" +
        "</div>";
}

// Bits que recorren la línea serie. Se empieza por el chip más lejano al ESP32
// (el primero que entra en los 165 y el último que recibe en los 595) y, dentro
// de cada byte, del bit 7 al 0.
function hwSerialChain(chips) {
    var list = chips || [];
    var groups = '';
    var order = [];

    for (var i = list.length - 1; i >= 0; i--) {
        var byte = parseInt(String(list[i].byte || '0x0'), 16);
        var high = '';
        var low = '';

        for (var k = 7; k >= 4; k--) high += ((byte >> k) & 1) ? '1' : '0';
        for (var j = 3; j >= 0; j--) low += ((byte >> j) & 1) ? '1' : '0';

        groups += "<span class='hw-chain-group'>" + high + ' ' + low + "</span>";
        order.push(hwEsc(list[i].name));
    }

    if (!groups) {
        return '';
    }

    return "<div class='hw-chain'>" +
        "<div class='hw-chain-title'>Cadena serie · " + (list.length * 8) + " bits</div>" +
        "<div class='hw-chain-bits'>" + groups + "</div>" +
        "<div class='hw-chain-order'>" + order.join(' → ') + " → ESP32</div>" +
        "</div>";
}

// pinNames sustituye el nombre de pata que manda el firmware (el 165 llama
// A..H a sus entradas y no D0..D7).
function hwChipsTables(chips, labelKey, pinNames, type, model) {
    var html = '';
    var list = chips || [];

    for (var i = 0; i < list.length; i++) {
        var chipType = type;

        if (!chipType) {
            var firstPin = (list[i].pins && list[i].pins[0]) ? String(list[i].pins[0].pin || '') : '';
            chipType = /^Q[A-H]$/.test(firstPin) ? '595' : '165';
        }

        var defs = hwChipDefs(chipType, i);

        html += hwChipTable(list[i], labelKey, pinNames, defs, model, (i === 0) ? 0 : 8);

        // La cadena se lee de dos en dos: al cerrar cada pareja de chips
        if ((i % 2) === 1 || i === (list.length - 1)) {
            html += hwSerialChain(list.slice(Math.max(0, i - (i % 2)), i + 1));
        }
    }

    return html;
}

// ===================== Réplica del chip físico (DIP-16) =====================
// Para saber qué pata tocar con el polímetro se dibuja el chip tal cual está en
// la placa: muesca arriba, pin 1 arriba a la izquierda, patas 1..8 en el lado
// izquierdo y 16..9 en el derecho, con el nombre de cada pata y su valor.
//
// Los nombres y números de pata son los del datasheet (TI SN74HC165 / SN74HC595):
// el 165 llama A..H a sus entradas paralelas (A = bit 0 ... H = bit 7) y el 595
// QA..QH a sus salidas.
//
// mode: 'data'  -> nivel leído del bus (lo trae hw_status)
//       'gnd'   -> 0 V fijo
//       'vcc'   -> nivel alto fijo (logicVolts)
//       'pulse' -> señal del ESP32 que conmuta: no se puede medir en continua
//       'none'  -> pata que el firmware no lee


var HW_PIN_NAMES_165 = ['A', 'B', 'C', 'D', 'E', 'F', 'G', 'H'];

// Pata del JSON que corresponde a una definición: manda el nombre de pata
// (A..H / QA..QH); el bit solo se usa si no hay nombre.
function hwDipDataPin(chip, def) {
    var pins = chip.pins || [];

    for (var i = 0; i < pins.length; i++) {
        if (pins[i].pin === def.name) {
            return pins[i];
        }
    }

    return null;
}

// Nota de una pata de control: lleva el GPIO del bus cuando lo hay
// Señal del bus que lleva cada pata de control (se deduce del nombre, no del cfg)
function hwSignalOf(def, ctx) {
    switch (def.name) {
        case 'SH/LD':
        case 'RCLK':
            return 'latch';
        case 'CLK':
        case 'SRCLK':
            return 'clock';
        case 'OE':
            return 'enable';
        case 'SER':
            return 'data';
        case 'QH':
            return 'out';
    }

    return null;
}

// Clave del bus para cada señal, según sea el panel o los relés
function hwBusKey(signal, kind) {
    if (kind === 'relay') {
        return { latch: 'latch', clock: 'clock', data: 'data', enable: 'enable' }[signal];
    }

    return { latch: 'load', clock: 'clock', data: 'data595', enable: 'enable595', out: 'data165' }[signal];
}

function hwDipPinState(def, chip, ctx) {
    var state = { note: '', cls: '', leg: '', disabled: false };

    if (def.mode == 'data') {
        var data = hwDipDataPin(chip, def);

        if (data) {
            var label = data[ctx.labelKey];

            if (label && label != '-') {
                state.note = hwPinText(data, ctx.labelKey, def, ctx.model,
                    hwNumDev(data, ctx.labelKey, def, ctx.model));
            }

            state.cls = data.level ? 'hw-dip-hi' : 'hw-dip-lo';
            state.leg = hwLevelClass(data.level);
            state.disabled = hwPlugDisabled(ctx.model, hwNumDev(data, ctx.labelKey, def, ctx.model));
        }

        return state;
    }

    state.note = def.note;

    if (def.mode == 'gnd') {
        state.cls = 'hw-dip-lo';
    } else if (def.mode == 'vcc') {
        state.cls = 'hw-dip-hi';
        state.leg = 'hw-high';
    }

    return state;
}

function hwDipPinHtml(def, state) {
    // Rejilla de 7 columnas: info | nº | pata | cuerpo | pata | nº | info.
    // Patas 1..8 a la izquierda y 16..9 a la derecha, cada una en su fila, así
    // los números y las patas quedan siempre alineados.
    var right = def.n > 8;
    var row = right ? (17 - def.n) : def.n;
    var infoCol = right ? 7 : 1;
    var numCol = right ? 6 : 2;
    var legCol = right ? 5 : 3;

    return "<div class='hw-dip-info" + (right ? " hw-dip-info-r" : "") +
        (state.cls ? " " + state.cls : "") +
        (state.disabled ? " hw-dip-off" : "") +
        "' style='grid-area:" + row + " / " + infoCol + "'>" +
        "<span class='hw-dip-fn'>" + hwEsc(def.name) + "</span>" +
        (state.note ? "<span class='hw-dip-note'>" + state.note + "</span>" : "") +
        "</div>" +
        "<span class='hw-dip-num" + (right ? " hw-dip-num-r" : "") +
        "' style='grid-area:" + row + " / " + numCol + "'>" + def.n + "</span>" +
        "<span class='hw-dip-leg " + state.leg + "' style='grid-area:" + row + " / " + legCol + "'></span>";
}

function hwDipDrawing(chip, labelKey, defs, model, bus, kind, index, total) {
    var ctx = {
        labelKey: labelKey,
        bus: bus || model.bus || {},
        kind: kind || 'panel',
        index: index,
        total: total,
        logicVolts: model.logicVolts,
        model: model,
        def: null
    };
    var pins = '';

    for (var i = 0; i < defs.length; i++) {
        var def = defs[i];
        pins += hwDipPinHtml(def, hwDipPinState(def, chip, ctx));
    }

    var chipKind = (defs.length && defs[0].name === 'QB') ? '74HC595' : '74HC165';

    return "<div class='hw-dip'>" +
        pins +
        "<div class='hw-dip-body'>" +
        "<span class='hw-dip-notch'></span>" +
        "<span class='hw-dip-kind'>" + chipKind + "</span>" +
        "<span class='hw-dip-ref'>" + hwEsc(chip.name) + "</span>" +
        "<span class='hw-dip-ref'>" + hwEsc(chip.byte) + "</span>" +
        "</div>" +
        "</div>";
}

function hwDipLegend() {
    return hwNote('Texto en <b class=\'hw-dip-hi\'>verde</b> = nivel alto;<br>' +
        'Texto en blanco = nivel bajo.');
}

function hwDipDrawings(chips, labelKey, type, model) {
    var list = chips || [];
    var html = '';

    // Los 595 de relés (placa main) tienen su propio conexionado y su bus
    var isRelay = (type === 'relay') || (type === 'relay595');
    var bus = isRelay ? (model.relayBus || {}) : (model.bus || {});

    for (var i = 0; i < list.length; i++) {
        var defs = hwChipDefs(isRelay ? 'relay' : type, i);

        if (!defs.length) {
            return html;    // sin mapa de patas (cfg sin cargar) no hay dibujo
        }

        html += hwDipDrawing(list[i], labelKey, defs, model, bus, isRelay ? 'relay' : 'panel', i, list.length);
    }

    return html ? html + hwDipLegend() : '';
}

function hwStatusLedsTable(leds) {
    var rows = '';

    for (var i = 0; i < leds.length; i++) {
        var led = leds[i];
        rows += "<tr>" +
            "<td>" + hwEsc(led.name) + "</td>" +
            "<td>GPIO " + hwEsc(led.gpio) + "</td>" +
            "<td class='hw-level " + hwLevelClass(led.level) + "'>" + (led.level ? '1' : '0') + "</td>" +
            "<td class='hw-volts " + hwLevelClass(led.level) + "'>" + hwVolts(led.volts) + "</td>" +
            "</tr>";
    }

    return "<table class='custom-table hw-table'>" +
        "<thead><tr><th>LED</th><th>GPIO</th><th>Nivel</th><th>Voltaje</th></tr></thead>" +
        "<tbody>" + rows + "</tbody>" +
        "</table>";
}

// Chips 595 de relés: placa main. Admite el formato objeto actual y el array antiguo.
function hwRelayChips(model) {
    var relays = (model && model.chips595Relays) ? model.chips595Relays : {};

    if (Array.isArray(relays)) {
        relays = relays[0] || {};
    }

    return relays.chips || [];
}

// Estado del hardware (JSON de hw_status) → callback(model) o callback(null)
function hwFetchStatus(callback) {
    var called = false;

    return r('/webserver_api?action=hw_status', true, false, function (data) {
        called = true;

        var model = null;

        try {
            model = JSON.parse(data);
        } catch (e) {
            console.error('hw_status: JSON inválido', e);
        }

        callback(model);
    }, false).then(function () {
        if (!called) {
            callback(null);
        }
    });
}

function hwStatusError() {
    return "<div class='flash-message error flash-visible'>No se pudo leer el estado del hardware.</div>";
}

// ===================== Refresco automático =====================
// Las páginas de test se refrescan cada 5 s volcando sólo los valores nuevos
// sobre el DOM existente: no se recarga la página ni se recrean las tablas.
var HW_AUTO_REFRESH_MS = 5000;
var hwAutoRefreshTimer = null;
var hwAutoRefreshBusy = false;
var hwRefreshCountdown = null;

function hwAutoRefreshSuccess() {
    if (hwRefreshCountdown) hwRefreshCountdown.success();
}

function hwAutoRefreshFailure() {
    if (hwRefreshCountdown) hwRefreshCountdown.fail();
}

function hwStartAutoRefresh(refreshFn) {
    if (hwAutoRefreshTimer !== null) {
        return;
    }

    hwRefreshCountdown = createRefreshCountdown('hw-updated-at');
    hwRefreshCountdown.schedule(HW_AUTO_REFRESH_MS);
    hwRefreshCountdown.start();

    hwAutoRefreshTimer = setInterval(function () {
        if (!document.getElementById('hw-status')) {
            clearInterval(hwAutoRefreshTimer);
            hwAutoRefreshTimer = null;
            return;
        }

        if (hwRefreshCountdown) hwRefreshCountdown.schedule(HW_AUTO_REFRESH_MS);

        if (hwAutoRefreshBusy) {
            return;
        }

        hwAutoRefreshBusy = true;

        var pending = refreshFn(true);
        if (pending && typeof pending.then === 'function') {
            pending.then(function () {
                hwAutoRefreshBusy = false;
            }, function () {
                hwAutoRefreshBusy = false;
            });
        } else {
            hwAutoRefreshBusy = false;
        }
    }, HW_AUTO_REFRESH_MS);
}

// Actualiza el HTML de un contenedor reutilizando los nodos que no cambian
function hwSetHtml(box, html) {
    if (!box) {
        return;
    }

    if (box._hwHtml === html) {
        return;
    }

    if (!box._hwHtml) {
        box.innerHTML = html;
        box._hwHtml = html;
        return;
    }

    var holder = document.createElement('div');
    holder.innerHTML = html;
    hwPatchChildren(box, holder);
    box._hwHtml = html;
}

function hwSameNodeType(current, next) {
    if (current.nodeType !== next.nodeType) {
        return false;
    }

    return current.nodeType !== 1 || current.tagName === next.tagName;
}

function hwPatchAttributes(current, next) {
    for (var i = current.attributes.length - 1; i >= 0; i--) {
        var name = current.attributes[i].name;

        if (!next.hasAttribute(name)) {
            current.removeAttribute(name);
        }
    }

    for (var j = 0; j < next.attributes.length; j++) {
        var attr = next.attributes[j];

        if (current.getAttribute(attr.name) !== attr.value) {
            current.setAttribute(attr.name, attr.value);
        }
    }
}

function hwPatchChildren(current, next) {
    var cur = current.firstChild;
    var nxt = next.firstChild;

    while (nxt) {
        var nxtNext = nxt.nextSibling;

        if (!cur) {
            current.appendChild(nxt);
            cur = null;
        } else if (hwSameNodeType(cur, nxt)) {
            hwPatchNode(cur, nxt);
            cur = cur.nextSibling;
        } else {
            current.replaceChild(nxt, cur);
            cur = nxt.nextSibling;
        }

        nxt = nxtNext;
    }

    while (cur) {
        var curNext = cur.nextSibling;
        current.removeChild(cur);
        cur = curNext;
    }
}

function hwPatchNode(current, next) {
    if (current.nodeType === 1) {
        hwPatchAttributes(current, next);
        hwPatchChildren(current, next);
        return;
    }

    if (current.nodeType === 3 || current.nodeType === 8) {
        if (current.nodeValue !== next.nodeValue) {
            current.nodeValue = next.nodeValue;
        }
    }
}