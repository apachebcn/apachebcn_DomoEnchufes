/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 *
 * Render de la página de login. El ESP32 sirve la página con
 * window.LOGIN_MODEL = { error: "..." } y aquí se inyecta el template.
 */
// login.css y el favicon se declaran con <link> estático en html_template__login
// (si se inyectan por JS la página se pinta sin estilos y salta al aplicarse).

// Logo: se deduce del propio src de login.js (<VPS>/assets/js/login.js), así no
// hay que hardcodear el dominio del VPS en la plantilla.
(function () {
    var scripts = document.getElementsByTagName('script');
    var src = (document.currentScript && document.currentScript.src) ||
              (scripts.length ? scripts[scripts.length - 1].src : '');
    window.LOGIN_LOGO_URL = src ? src.replace(/\/js\/login\.js(\?.*)?$/, '/images/logo.webp') : '';
})();

function loginRender(model) {
    var root = document.getElementById("login-root");
    if (!root) return;

    var template = (typeof window.LOGIN_TEMPLATE === "string") ? window.LOGIN_TEMPLATE : "";
    if (!template) {
        root.innerHTML = "<div class='login-error'>No se pudo cargar login.template.js desde /assets.</div>";
        return;
    }

    var error = (model && model.error) ? String(model.error) : "";
    var errorHtml = error ? "<div class='login-error'>" + error + "</div>" : "";

    // Destino tras validar el login (viene de ?redirect= en la URL del login y
    // el servidor lo pasa en LOGIN_MODEL.redirect). Va a un input hidden.
    var redirect = (model && model.redirect) ? String(model.redirect) : "";

    root.innerHTML = template.split("{{ERROR}}").join(errorHtml)
        .split("{{REDIRECT}}").join(escapeHtmlAttr(redirect))
        .split("{{LOGO}}").join(escapeHtmlAttr(window.LOGIN_LOGO_URL || ""));
}

function escapeHtmlAttr(value) {
    return String(value).replace(/&/g, '&amp;').replace(/</g, '&lt;')
        .replace(/>/g, '&gt;').replace(/"/g, '&quot;').replace(/'/g, '&#39;');
}
