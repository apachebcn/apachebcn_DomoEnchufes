/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
// Cuenta atrás del refresco automático junto al título: "(Actualizar en Ns)"
function createRefreshCountdown(elementId) {
    var nextAt = Date.now();
    var failed = false;
    var timer = null;

    function paint() {
        var el = document.getElementById(elementId);
        if (!el) {
            if (timer !== null) {
                clearInterval(timer);
                timer = null;
            }
            return;
        }

        var left = 0;
        if (!failed) {
            left = Math.ceil((nextAt - Date.now()) / 1000);
            if (left < 1) left = 1;
        }

        el.textContent = '(Actualizar en ' + left + 's)';
    }

    return {
        start: function () {
            if (timer === null) {
                timer = setInterval(paint, 1000);
            }
            paint();
        },
        schedule: function (ms) {
            nextAt = Date.now() + ms;
            paint();
        },
        success: function () {
            failed = false;
            paint();
        },
        fail: function () {
            failed = true;
            paint();
        },
        tick: paint
    };
}

function renderPageContent(text) {
    // Render por innerHTML en #page-root (sin document.write): así no hay aviso
    // de "Unbalanced tree" ni reparseo especulativo de los datos de red.
    // #page-root lo define html_template__header dentro de .content.
    var root = document.getElementById('page-root');
    if (root) {
        root.innerHTML = text;
    } else {
        console.error('renderPageContent(): no se encontró #page-root');
    }
}

// Expande los <script>fn(...)</script> que algunos templates embeben para generar
// controles: evalúa las llamadas (que ahora devuelven strings HTML) y las sustituye
// por su salida. Solo procesa contenido estático de nuestros propios templates
// (helpers cr_*, tmt, tr_rl, renderLoggerRow, ...). Las declaraciones de función
// (p.ej. htmlScanWifi) se evalúan en scope global y no generan HTML.
function expandTemplateScripts(tpl) {
    return String(tpl).replace(/<script>([\s\S]*?)<\/script>/g, function(m, code) {
        code = code.trim();
        if (!code) return '';
        // Declaración de función: definirla en global (no produce HTML).
        if (/^function\b/.test(code)) {
            try { (0, eval)(code); } catch (e) { console.error('expandTemplateScripts:', e); }
            return '';
        }
        var out = '';
        code.split(';').forEach(function(stmt) {
            stmt = stmt.trim();
            if (!stmt) return;
            try {
                var r = (0, eval)(stmt);
                if (typeof r === 'string') out += r;
            } catch (e) {
                console.error('expandTemplateScripts:', stmt, e);
            }
        });
        return out;
    });
}

// ============================================================================
//  El <head> estático (metas, título, bootstrap, base.css, jQuery/Popper/
//  Bootstrap y los JS del header) lo sirve ahora el ESP32 en
//  html_template__header como tags normales (<link>/<script>), SIN document.write.
//
//  Motivo: Chrome bloquea los scripts cross-site (CDNs y VPS) que se inyectan
//  con document.write() cuando la conexión es lenta ("A parser-blocking, cross
//  site script ... is invoked via document.write"). Con tags reales en el HTML
//  esa restricción no aplica y el bloqueo desaparece.
//
//  base.js solo aporta helpers globales. El CSS de cada página va en el <head>
//  estático (variable PAGE_CSS_TAG que pone su html_page.cpp): si se inyecta por
//  JS, la página se pinta sin estilos y "salta" al aplicarse (reflow visible).
// ============================================================================

// ============================================================================
//  Detección de sesión caducada/expulsada en respuestas AJAX.
//  El servidor responde 302 → /login cuando no hay sesión válida (las sesiones
//  viven en RAM: un reinicio del ESP32 o expulsar la sesión más antigua las
//  invalida). fetch() sigue la redirección por defecto y acaba recibiendo la
//  página de login (HTML) con status 200. Sin esta comprobación, r.json()
//  falla con el mensaje críptico "JSON.parse: unexpected character at line 1
//  column 1" (el '<' del HTML). Devuelve true si la respuesta vino de una
//  redirección a /login (o no es JSON sin venir de una redirección).
// ============================================================================
function isLoginRedirectResponse(resp) {
    if (!resp || !resp.headers || typeof resp.headers.get !== 'function') return false;
    var ct = resp.headers.get('content-type') || '';
    if (/json/i.test(ct)) return false;
    var redirected = false;
    var url = '';
    try { redirected = !!resp.redirected; } catch (e) {}
    try { url = resp.url || ''; } catch (e) {}
    return redirected || /\/login(\?.*)?$/.test(url);
}

// Texto plano multilínea (p.ej. info WiFi) -> convierte saltos de línea a <br>
// Se normaliza \r\n y \n\r a un solo salto y se colapsan las líneas vacías
// (getStrInfo de WiFi usa \n\r; sin esto saldrían líneas en blanco entre cada dato).
function formatMultiLine(text) {
    return String(text || '')
        .replace(/\r\n/g, '\n')   // CRLF
        .replace(/\n\r/g, '\n')   // LFCR (p. ej. Wifi.getStrInfo)
        .replace(/\r/g, '\n')     // CR suelto
        .replace(/\n{2,}/g, '\n') // colapsar líneas vacías
        .replace(/\n/g, '<br>');
}

function logout() {
    // Logout estándar: el servidor destruye la sesión, borra la cookie y redirige a /login
    window.location.href = "/logout";
}

// showLoading=false evita el overlay global (#loading) en acciones rápidas que
// solo actualizan un texto: así la página no "parpadea" como si se recargara.
// Devuelve una Promise que se resuelve siempre (éxito o error) para que el
// llamador pueda reactivar el control que lanzó la petición.
function r(url, withTimeStamp = false, alertResponse = false, callback = null, showLoading = true) {
    if (withTimeStamp) {
        var timestamp = new Date().getTime();
        url = url + '&t=' + timestamp;
    }

    if (showLoading) lo_on();
    return new Promise(function (resolve) {
        requestAnimationFrame(() => {
            fetch(url)
                .then(response => {
                    if (!response.ok) {
                        lo_off();
                        throw new Error('Error en la solicitud');
                    }

                    console.info("Enviado comando " + url);
                    return response.text();
                })
                .then(data => {
                    lo_off();
                    // console.log('Respuesta del termostato:', data);
                    if (alertResponse) alert(data);
                    if (callback) callback(data); // ← ahora sí está definido
                })
                .catch(error => {
                    lo_off();
                    console.error('Hubo un error:', error);
                })
                .then(function () {
                    resolve();
                });
        });
    });
}

function goe(n) {
    return document.getElementById(n);
}

function lo_get() {
    return goe('loading');
}

function lo_on() {
    a = lo_get();
    if (a) {
        a.style.display = "block";
    }

}

function lo_off() {
    a = lo_get();
    if (a) {
        a.style.display = "none";
    }

}

document.addEventListener('DOMContentLoaded', function() {
    const loading = lo_get();

    // Los controles marcados con data-no-loading resuelven su acción por AJAX y
    // se actualizan en su sitio: no deben tapar la página con el overlay global.
    function LSL(s, e) {
        document.querySelectorAll(s).forEach(el =>
            el.addEventListener(e, () => requestAnimationFrame(() => {
                if (loading && !el.hasAttribute('data-no-loading')) lo_on()
            }))
        )
    }

    LSL("a.SL", "click");
    LSL("form.SL", "submit");
    LSL("button.SL", "click");

    // Flash inline de guardado en formularios de configuración
    // (aparece y se auto-oculta).
    showPageSaveFlash();
});

// Flash inline de guardado. Tras un POST de guardado en una página /config_*,
// el servidor deja el resultado en window.BASE_HEADER_MODEL (displayOk/displayError).
// Pintamos un flash inline en #flashContainer (encima del botón Guardar) y lo
// auto-ocultamos a los 5 segundos, ocultando a la vez el flash del header para
// no duplicar el aviso.
function showPageSaveFlash() {
    var h = window.BASE_HEADER_MODEL;
    if (!h) return;
    var ok = h.displayOk === 'block';
    var err = h.displayError === 'block';
    if (!ok && !err) return;

    var container = document.getElementById('flashContainer');
    if (!container) return;

    var div = document.createElement('div');
    div.className = 'flash-message ' + (ok ? 'success' : 'error');
    // Se muestra el texto que envía el servidor (incluye nº de valores/bytes),
    // y sólo si viene vacío se usa el mensaje genérico.
    var serverMsg = ok ? h.flashOk : h.flashError;
    div.textContent = (serverMsg && String(serverMsg).trim() !== '')
        ? String(serverMsg)
        : (ok ? 'Configuración guardada' : 'Error al guardar la configuración');
    div.style.display = 'block';
    container.appendChild(div);

    // Evita duplicar con el flash del header (aquí importa el inline).
    var hOk = document.getElementById('flash-message.success');
    var hErr = document.getElementById('flash-message.error');
    if (hOk) hOk.classList.remove('display-block');
    if (hErr) hErr.classList.remove('display-block');

    setTimeout(function() {
        if (div.parentNode) div.parentNode.removeChild(div);
    }, 5000);
}
// Al volver atrás (bfcache o historial)
window.addEventListener('pageshow', function() {
    lo_off();
});
window.addEventListener('popstate', function() {
    lo_off();
});
document.addEventListener('visibilitychange', function() {
    if (document.visibilityState === 'visible') lo_off();
});
if (document.visibilityState === 'visible') {
    lo_off();
}

function sb(bi) {
    var o = goe(bi);
    if (o) {
        o.style.fontWeight = "bold";
        o.style.backgroundColor = "#1d4ed8";
    }

}

function cr_t(cn, cv, cls, wtd, extraclass) {
    if (extraclass) cls += ' ' + extraclass;
    var h = "";
    if (wtd == 1) h += `<td>`;
    if (wtd == 2) h += `<td class='tdc'>`;
    h += `<div class='hhh' id='hhh'>C:${cn}</div>`;
    h += `<input class='${cls}' type='text' name='${cn}' value='${cv}'>`;
    if (wtd > 0) h += `</td>`;
    return h;
}

function cr_n(cn, cv, cls, wtd, extraclass) {
    if (extraclass) cls += ' ' + extraclass;
    var h = "";
    if (wtd == 1) h += `<td>`;
    if (wtd == 2) h += `<td class='tdc'>`;
    h += `<div class='hhh' id='hhh'>C:${cn}</div>`;
    h += `<input class='${cls}' type='number' name='${cn}' value='${cv}'>`;
    if (wtd > 0) h += `</td>`;
    return h;
}

function cr_t80(cn, cv, wtd, extraclass) {
    return cr_t(cn, cv, "text80", wtd, extraclass);
}

function cr_n80(cn, cv, wtd, extraclass) {
    return cr_n(cn, cv, "text80", wtd, extraclass);
}

function cr_t200(cn, cv, wtd) {
    return cr_t(cn, cv, "text200", wtd);
}

function cr_n200(cn, cv, wtd) {
    return cr_n(cn, cv, "text200", wtd);
}

function cr_t500(cn, cv, wtd) {
    return cr_t(cn, cv, "text500", wtd);
}

function cr_n500(cn, cv, wtd) {
    return cr_n(cn, cv, "text500", wtd);
}

function cr_bs1(cn, cv, wtd, c) {
    var ch = "";
    var color = "";
    if (c == "green") color = "slider-green";
    if (c == "lightgreen") color = "slider-lightgreen";
    if (c == "blue") color = "slider-blue";
    if (c == "coral") color = "slider-coral";
    if (c == "red") color = "slider-red";
    if (cv == "1") ch = "CHECKED";
    var h = "";
    if (wtd) h += `<td class='tdc'>`;
    h += `<div class='hhh' id='hhh'>C:${cn}</div>`;
    h += `<input type='hidden' name='${cn}' value='0'>
<label class='switch'>
<input type='checkbox' name='${cn}' value='1' ${ch}>
<span class='slider ${color}'></span>
</label>`;
    if (wtd > 0) h += `</td>`;
    return h;
}

function cr_bt_s() {
    return `<input class="SL btn-action" type="submit" value="💾 GUARDAR">`;
}

// Variante roja del botón GUARDAR para las páginas de configuración que llevan
// los botones de WebApp (sensors, pumps, relays y relays_rules).
function cr_bt_s_red() {
    return `<input class="SL btn-action red" type="submit" value="💾 GUARDAR">`;
}

// Botones de exportación/importación de configuración con la WebApp. Se colocan
// a continuación del botón GUARDAR en las páginas de configuración.
// No llevan clase SL: la acción ya muestra el overlay desde r(), y así una
// confirmación cancelada no deja el overlay de carga visible.
function cr_bt_webapp() {
    return "<button type='button' class='btn-action red mg-l4 mg-r4' onclick='configWebappExport();'>Exportar a WebApp</button>" +
        "<button type='button' class='btn-action red' onclick='configWebappImport();'>Importar de WebApp</button>";
}

// Exporta la configuración actual del termostato a la WebApp (con confirmación).
function configWebappExport() {
    if (!confirm('¿Exportar la configuración actual a la WebApp?')) return;
    r('/webserver_api?action=call_export_config', 1, 1);
}

// Importa la configuración desde la WebApp, sobrescribiendo la actual (con confirmación).
function configWebappImport() {
    if (!confirm('¿Importar la configuración desde la WebApp? Se sobrescribirá la configuración actual.')) return;
    r('/webserver_api?action=call_import_config', 1, 1);
}

// Pide confirmación antes de enviar el formulario de configuración. Se invoca
// desde el render de las páginas que lo requieren, tras renderPageContent().
// Al cancelar se detiene la propagación para que el listener genérico de
// base.js (registrado en DOMContentLoaded) no muestre el overlay de carga.
function configConfirmSaveOnSubmit() {
    var form = document.querySelector('#page-root form.SL');
    if (!form || form.dataset.confirmSaveBound === '1') return;
    form.dataset.confirmSaveBound = '1';
    form.addEventListener('submit', function(ev) {
        if (!confirm('¿Guardar la configuración?')) {
            ev.preventDefault();
            ev.stopImmediatePropagation();
        }
    });
}


