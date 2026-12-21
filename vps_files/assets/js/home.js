/*
 * Gestor de enchufes por WiFi
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */

// Mismo bloqueo que aplica el firmware (SHIFTBUS_MIN_SWITCH_MS): al apagar un
// enchufe SOLO sus botones de encendido quedan bloqueados este tiempo. Apagar
// nunca se bloquea y el resto de enchufes siguen operativos.
var HOME_SWITCH_COOLDOWN_MS = 1000;

// Refresco automático de los valores de la tabla (sin recargar la página)
var HOME_REFRESH_MS = 5000;

// Modelo actual de los enchufes (array de ButtonsView::toJson)
var homePlugs = [];

// Estado de UI por enchufe (clave = nº de botón)
var homePlugBusy = {};          // true mientras hay una petición en curso
var homePlugCooldownUntil = {}; // timestamp hasta el que no se puede encender
var homeTimerInterval = null;   // refresco del contador de tiempo ON
var homeRefreshInterval = null; // refresco automático de los valores
var homeRefreshCountdown = null; // cuenta atrás "(Actualizar en Ns)"
var homeRefreshInFlight = false;
var homeModelSeq = 0;           // cambia con cada acción para descartar lecturas obsoletas
var homePendingActions = 0;     // peticiones de usuario en curso

function homePlugCoolingDown(n) {
    return Date.now() < (homePlugCooldownUntil[n] || 0);
}

// Bloquea temporalmente el reencendido de un enchufe tras apagarlo
function homePlugStartCooldown(n) {
    var until = Date.now() + HOME_SWITCH_COOLDOWN_MS;
    homePlugCooldownUntil[n] = until;

    setTimeout(function () {
        if (homePlugCooldownUntil[n] === until) {
            delete homePlugCooldownUntil[n];
            homeRenderRows();
        }
    }, HOME_SWITCH_COOLDOWN_MS + 20);
}

// APAGAR: sólo se bloquea mientras hay una petición en curso para ese enchufe
function homePlugOffDisabledAttr(n) {
    return homePlugBusy[n] ? " disabled" : "";
}

// ENCENDER: se bloquea con la petición en curso y con el retardo tras el apagado
function homePlugOnDisabledAttr(n) {
    return (homePlugBusy[n] || homePlugCoolingDown(n)) ? " disabled" : "";
}

function homeEsc(value) {
    if (value === undefined || value === null) return '';
    return String(value)
        .replace(/&/g, '&amp;')
        .replace(/</g, '&lt;')
        .replace(/>/g, '&gt;')
        .replace(/"/g, '&quot;');
}

function homePlugHasLongPress(b) {
    return String(b.prop || '').indexOf('1') !== -1;
}

function homePlugClockIcon(cls, title) {
    return "<span class='home-plug-timer " + cls + "' title='" + title + "' aria-label='" + title + "'>" +
        "<svg viewBox='0 0 24 24' width='18' height='18' aria-hidden='true'>" +
        "<circle cx='12' cy='12' r='9' fill='none' stroke='currentColor' stroke-width='2'></circle>" +
        "<path d='M12 7v5l3 2' fill='none' stroke='currentColor' stroke-width='2' stroke-linecap='round' stroke-linejoin='round'></path>" +
        "</svg></span>";
}

function homePlugScheduleIcons(b) {
    var html = '';

    if (String(b.tonEn) === '1') {
        html += homePlugClockIcon('home-plug-timer-on', 'Programación para encender');
    }
    if (String(b.toffEn) === '1') {
        html += homePlugClockIcon('home-plug-timer-off', 'Programación para apagar');
    }

    return html;
}

function homePlugActionInner(b) {
    if (String(b.en) !== '1') {
        return "desactivado";
    }

    var on = String(b.state) === '1';
    var html = "";

    if (on) {
        html += "<button type='button' class='SL home-plug-btn' data-n='" + b.n + "' data-act='off'" +
            homePlugOffDisabledAttr(b.n) +
            " data-no-loading>APAGAR</button>";
    } else {
        html += "<button type='button' class='SL home-plug-btn' data-n='" + b.n + "' data-act='on'" +
            homePlugOnDisabledAttr(b.n) +
            " data-no-loading>ENCENDER</button>";
    }

    if (homePlugHasLongPress(b)) {
        html += "<button type='button' class='SL home-plug-btn home-plug-btn-long' data-n='" + b.n + "' data-act='long'" +
            homePlugOnDisabledAttr(b.n) +
            " data-no-loading title='Pulsación larga: enciende los enchufes marcados en Propagar'>PULSAR LARGO</button>";
    }

    html += homePlugScheduleIcons(b);
    return html;
}

// Firma visual de la celda de acciones: sólo se repinta si cambia
function homePlugActionKey(b) {
    return [
        String(b.en) === '1' ? '1' : '0',
        String(b.state) === '1' ? '1' : '0',
        homePlugHasLongPress(b) ? '1' : '0',
        String(b.tonEn) === '1' ? '1' : '0',
        String(b.toffEn) === '1' ? '1' : '0',
        homePlugBusy[b.n] ? '1' : '0',
        homePlugCoolingDown(b.n) ? '1' : '0'
    ].join('');
}

function homePlugActionCell(b) {
    var enabled = String(b.en) === '1';
    var cls = enabled ? 'home-plug-actions' : 'tdc home-plug-note';

    return "<td id='home-plug-action-" + b.n + "' class='" + cls + "' data-key='" + homePlugActionKey(b) + "'>" +
        homePlugActionInner(b) +
        "</td>";
}

function homePad2(value) {
    return (value < 10 ? '0' : '') + value;
}

function homeFormatElapsed(totalSec) {
    totalSec = Math.max(0, Math.floor(totalSec));

    var hours = Math.floor(totalSec / 3600);
    var minutes = Math.floor((totalSec % 3600) / 60);
    var seconds = totalSec % 60;

    return homePad2(hours) + ':' + homePad2(minutes) + ':' + homePad2(seconds);
}

// Segundos ON: los que informó el ESP32 al cargar el modelo + los transcurridos
function homePlugOnElapsedSec(b) {
    if (String(b.state) !== '1') return 0;

    var base = parseInt(b.onSec, 10);
    if (isNaN(base) || base < 0) base = 0;

    var receivedAt = (typeof b._onAt === 'number') ? b._onAt : Date.now();
    var extra = Math.floor((Date.now() - receivedAt) / 1000);

    return base + (extra > 0 ? extra : 0);
}

function homePlugOnTimeText(b) {
    if (String(b.en) !== '1' || String(b.state) !== '1') return '—';
    return homeFormatElapsed(homePlugOnElapsedSec(b));
}

// Marca el instante en que este navegador recibe el estado ON del enchufe
function homePlugMarkOnBase(b) {
    b._onAt = Date.now();
}

function homePlugPrepareOnTimers(plugs) {
    for (var i = 0; i < plugs.length; i++) {
        homePlugMarkOnBase(plugs[i]);
    }
}

function homeUpdateOnTimers() {
    for (var i = 0; i < homePlugs.length; i++) {
        var b = homePlugs[i];
        var cell = document.getElementById('home-plug-ontime-' + b.n);
        if (!cell) continue;

        var text = homePlugOnTimeText(b);
        if (cell.textContent !== text) {
            cell.textContent = text;
        }
    }
}

function homePlugRowClass(b) {
    var enabled = String(b.en) === '1';
    var on = String(b.state) === '1';

    return 'home-plug-row' + (enabled ? '' : ' home-plug-disabled') + (on ? ' home-plug-on' : ' home-plug-off');
}

// Una fila de la tabla por cada enchufe
function homePlugRow(b) {
    var on = String(b.state) === '1';

    return "<tr class='" + homePlugRowClass(b) + "' id='home-plug-" + b.n + "'>" +
        "<td class='tdc home-plug-num'>" + b.n + "</td>" +
        "<td class='home-plug-name'>" + homeEsc(b.name) + "</td>" +
        "<td class='tdc home-plug-state' id='home-plug-state-" + b.n + "'>" + (on ? 'ON' : 'OFF') + "</td>" +
        "<td class='tdc home-plug-ontime' id='home-plug-ontime-" + b.n + "' title='Tiempo encendido'>" +
        homePlugOnTimeText(b) + "</td>" +
        homePlugActionCell(b) +
        "</tr>";
}

// Actualiza in-place los valores de una fila ya pintada (sin recrear la tabla)
function homeSyncPlugRow(b) {
    var row = document.getElementById('home-plug-' + b.n);
    if (!row || row.children.length < 5) return false;

    var cls = homePlugRowClass(b);
    if (row.className !== cls) row.className = cls;

    var nameCell = row.children[1];
    var name = (b.name === undefined || b.name === null) ? '' : String(b.name);
    if (nameCell.textContent !== name) nameCell.textContent = name;

    var stateCell = document.getElementById('home-plug-state-' + b.n);
    var state = String(b.state) === '1' ? 'ON' : 'OFF';
    if (stateCell && stateCell.textContent !== state) stateCell.textContent = state;

    var onTimeCell = document.getElementById('home-plug-ontime-' + b.n);
    var onTime = homePlugOnTimeText(b);
    if (onTimeCell && onTimeCell.textContent !== onTime) onTimeCell.textContent = onTime;

    var actionCell = document.getElementById('home-plug-action-' + b.n);
    var actionKey = homePlugActionKey(b);
    if (actionCell && actionCell.getAttribute('data-key') !== actionKey) {
        actionCell.className = String(b.en) === '1' ? 'home-plug-actions' : 'tdc home-plug-note';
        actionCell.innerHTML = homePlugActionInner(b);
        actionCell.setAttribute('data-key', actionKey);
    }

    return true;
}

function homeRenderRows() {
    var root = document.getElementById('home-plugs-root');
    if (!root) return;

    for (var i = 0; i < homePlugs.length; i++) {
        if (!homeSyncPlugRow(homePlugs[i])) {
            var rows = '';
            for (var j = 0; j < homePlugs.length; j++) {
                rows += homePlugRow(homePlugs[j]);
            }
            root.innerHTML = rows;
            return;
        }
    }
}

// Cambia el estado de un enchufe en el modelo y repinta las filas
function homeSetPlugState(n, on) {
    for (var i = 0; i < homePlugs.length; i++) {
        if (String(homePlugs[i].n) === String(n)) {
            homePlugs[i].state = on ? '1' : '0';
            homePlugs[i].onSec = 0;
            homePlugMarkOnBase(homePlugs[i]);
            break;
        }
    }

    homeRenderRows();
}

// Aplica el modelo recibido del ESP32 actualizando sólo los valores de la tabla.
// Conserva la base del contador ON si coincide con el servidor, para que el
// refresco cada 5 s no haga "saltar" el tiempo encendido.
function homeApplyModel(model) {
    if (!Array.isArray(model)) return;

    var prev = {};
    for (var i = 0; i < homePlugs.length; i++) {
        prev[homePlugs[i].n] = homePlugs[i];
    }

    var now = Date.now();
    for (var j = 0; j < model.length; j++) {
        var b = model[j];
        var old = prev[b.n];

        b._onAt = now;

        if (old && typeof old._onAt === 'number' &&
            String(old.state) === '1' && String(b.state) === '1') {
            var oldSec = parseInt(old.onSec, 10);
            if (isNaN(oldSec) || oldSec < 0) oldSec = 0;

            var localSec = oldSec + Math.floor((now - old._onAt) / 1000);
            var serverSec = parseInt(b.onSec, 10);

            if (!isNaN(serverSec) && Math.abs(localSec - serverSec) <= 2) {
                b.onSec = oldSec;
                b._onAt = old._onAt;
            }
        }
    }

    homePlugs = model;
    homeRenderRows();
    if (homeRefreshCountdown) homeRefreshCountdown.success();
}

// Relee el modelo del ESP32 (la pulsación larga puede encender varios enchufes).
// Si no se puede leer, se mantiene lo que ya se está mostrando.
function homeReload() {
    var seq = homeModelSeq;

    return fetch('/webserver_api?action=buttons_json&t=' + Date.now())
        .then(function (response) {
            if (!response.ok) throw new Error('HTTP ' + response.status);
            return response.json();
        })
        .then(function (model) {
            // Si hubo una acción mientras se leía, el modelo puede estar obsoleto
            if (seq !== homeModelSeq || homePendingActions > 0) return;
            homeApplyModel(model);
        })
        .catch(function (error) {
            console.error('homeReload:', error);
        });
}

function homeActionBegin() {
    homePendingActions++;
    homeModelSeq++;
}

function homeActionEnd() {
    if (homePendingActions > 0) homePendingActions--;
    homeModelSeq++;
}

// Refresco automático cada HOME_REFRESH_MS: sólo lee valores y los vuelca en la
// tabla existente, sin recargar la página ni rehacer las filas que no cambian
function homeRefreshValues() {
    if (homeRefreshInFlight || homePendingActions > 0) return;
    if (!document.getElementById('home-plugs-root')) return;

    homeRefreshInFlight = true;
    var seq = homeModelSeq;

    fetch('/webserver_api?action=buttons_json&t=' + Date.now())
        .then(function (response) {
            if (!response.ok) throw new Error('HTTP ' + response.status);
            return response.json();
        })
        .then(function (model) {
            if (seq !== homeModelSeq || homePendingActions > 0) return;
            homeApplyModel(model);
        })
        .catch(function (error) {
            console.warn('homeRefreshValues:', error);
            if (homeRefreshCountdown) homeRefreshCountdown.fail();
        })
        .then(function () {
            homeRefreshInFlight = false;
        });
}

// Aviso emergente: la orden no llegó al dispositivo
function homeShowError(message) {
    var old = document.getElementById('home-error-modal');
    if (old) old.parentNode.removeChild(old);

    var overlay = document.createElement('div');
    overlay.id = 'home-error-modal';
    overlay.className = 'home-modal-overlay';
    overlay.innerHTML =
        "<div class='home-modal'>" +
        "<div class='home-modal-title'>No se pudo enviar la orden</div>" +
        "<div class='home-modal-text'></div>" +
        "<button type='button' class='SL home-modal-ok'>ACEPTAR</button>" +
        "</div>";

    overlay.querySelector('.home-modal-text').textContent = message;
    overlay.querySelector('.home-modal-ok').addEventListener('click', function () {
        overlay.parentNode.removeChild(overlay);
    });

    document.body.appendChild(overlay);
}

// Envía una orden al ESP32. Si falla (sin WiFi, ESP32 apagado...) NO se toca el
// estado que se está mostrando: se avisa y se repinta el modelo tal cual estaba.
function homeRequest(url, onOk) {
    return fetch(url + '&t=' + Date.now())
        .then(function (response) {
            if (!response.ok) throw new Error('HTTP ' + response.status);
            return response.text();
        })
        .then(function (data) {
            console.info('home: ' + url + ' -> ' + data);
            onOk(data);
        })
        .catch(function (error) {
            console.error('home: ' + url, error);
            homeShowError('Comprueba la conexión WiFi e inténtalo de nuevo.');
        });
}

// Apaga todos los enchufes (botón OFF_ALL)
function homeAllOff() {
    var btn = document.getElementById('home-all-off-btn');
    if (btn && btn.disabled) return;
    if (btn) btn.disabled = true;

    homeActionBegin();

    for (var i = 0; i < homePlugs.length; i++) {
        homePlugBusy[homePlugs[i].n] = true;
    }
    homeRenderRows();

    homeRequest('/webserver_api?action=all_off', function () {
        for (var j = 0; j < homePlugs.length; j++) {
            var wasOn = String(homePlugs[j].state) === '1';

            homePlugs[j].state = '0';
            homePlugs[j].onSec = 0;
            homePlugMarkOnBase(homePlugs[j]);

            // Los que estaban encendidos se acaban de desconectar:
            // retardo antes de poder volver a encenderlos
            if (wasOn) {
                homePlugStartCooldown(homePlugs[j].n);
            }
        }
    }).then(function () {
        for (var k = 0; k < homePlugs.length; k++) {
            homePlugBusy[homePlugs[k].n] = false;
        }

        if (btn) btn.disabled = false;
        homeActionEnd();
        homeRenderRows();
    });
}

// Acción de un botón de la fila: 'on' (encender), 'off' (apagar) o 'long' (pulsación larga)
function homePlugAction(n, act) {
    if (homePlugBusy[n]) return;
    if (act !== 'off' && homePlugCoolingDown(n)) return;

    homePlugBusy[n] = true;
    homeActionBegin();
    homeRenderRows();

    function finish() {
        homePlugBusy[n] = false;
        homeActionEnd();
        homeRenderRows();
    }

    if (act === 'long') {
        var reloadAfter = false;

        homeRequest('/webserver_api?action=button_long&n=' + n, function () {
            reloadAfter = true;
        }).then(function () {
            finish();
            if (reloadAfter) homeReload();
        });
        return;
    }

    homeRequest('/webserver_api?action=button_toggle&n=' + n, function (resp) {
        var on = String(resp).trim() === '1';

        homeSetPlugState(n, on);

        // El firmware solo bloquea el reencendido: al apagar, este enchufe
        // arranca su propio retardo (los demás no se tocan)
        if (!on) {
            homePlugStartCooldown(n);
        }
    }).then(finish);
}

function homeRender(model) {
    sb('btn_home');

    var template = typeof window.HOME_TEMPLATE === 'string' ? window.HOME_TEMPLATE : '';

    if (!template) {
        renderPageContent("<div class='flash-message error flash-visible'>No se pudo cargar home.template.js desde /assets.</div>");
        return;
    }

    homePlugs = (model && model.buttons) ? model.buttons : [];
    homePlugBusy = {};
    homePlugCooldownUntil = {};
    homePlugPrepareOnTimers(homePlugs);

    var html = template.split('{{PLUGS}}').join(
        homePlugs.map(homePlugRow).join('')
    );

    renderPageContent(expandTemplateScripts(html));

    if (homeRefreshCountdown === null) {
        homeRefreshCountdown = createRefreshCountdown('home-updated-at');
    }
    homeRefreshCountdown.schedule(HOME_REFRESH_MS);
    homeRefreshCountdown.start();

    if (homeTimerInterval === null) {
        homeTimerInterval = setInterval(homeUpdateOnTimers, 1000);
    }

    if (homeRefreshInterval === null) {
        homeRefreshInterval = setInterval(function () {
            if (homeRefreshCountdown) homeRefreshCountdown.schedule(HOME_REFRESH_MS);
            homeRefreshValues();
        }, HOME_REFRESH_MS);
    }

    // Eventos por addEventListener (no depende de handlers inline)
    var root = document.getElementById('page-root');
    if (root) {
        var allOffBtn = document.getElementById('home-all-off-btn');
        if (allOffBtn) {
            allOffBtn.addEventListener('click', function () {
                homeAllOff();
            });
        }

        var plugsRoot = document.getElementById('home-plugs-root');
        if (plugsRoot) {
            plugsRoot.addEventListener('click', function (ev) {
                var btn = ev.target && ev.target.closest ? ev.target.closest('.home-plug-btn') : null;
                if (!btn) return;

                homePlugAction(parseInt(btn.getAttribute('data-n'), 10), btn.getAttribute('data-act'));
            });
        }
    }
}
