/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
function renderBaseHeaderShell(model) {
    var mount = document.getElementById('global-header-shell');
    if (!mount) return;

    var data = model || {};
    var template = typeof window.BASE_HEADER_TEMPLATE === 'string' ? window.BASE_HEADER_TEMPLATE : '';
    if (!template) return;

    var tokens = {
        TITLE: safeHeaderValue(data.title),
        DISPLAY_OK: safeHeaderValue(data.displayOk, 'none'),
        DISPLAY_ERROR: safeHeaderValue(data.displayError, 'none'),
        FLASH_OK: safeHeaderValue(data.flashOk),
        FLASH_ERROR: safeHeaderValue(data.flashError)
    };

    var html = Object.keys(tokens).reduce(function(acc, key) {
        return acc.split('{{' + key + '}}').join(String(tokens[key]));
    }, template);

    mount.innerHTML = html;

    // Auto-ocultar los mensajes flash del header a los pocos segundos
    // (mismo comportamiento que el flash local de la página).
    var flashOk = document.getElementById('flash-message.success');
    var flashError = document.getElementById('flash-message.error');
    var okVisible = flashOk && flashOk.className.indexOf('display-block') !== -1;
    var errVisible = flashError && flashError.className.indexOf('display-block') !== -1;
    if (okVisible || errVisible) {
        setTimeout(function() {
            if (flashOk) flashOk.classList.remove('display-block');
            if (flashError) flashError.classList.remove('display-block');
        }, 5000);
    }

    highlightActiveMenu(data.activeId);
}

function safeHeaderValue(value, fallback) {
    if (value === undefined || value === null) {
        return fallback !== undefined ? fallback : '';
    }

    return String(value);
}

function highlightActiveMenu(manualActiveId) {
    var currentPath = window.location.pathname;

    var activeId = manualActiveId;

    if (!activeId) {
        var link = document.querySelector('.navbar-nav a[href="' + currentPath + '"]');
        if (link) {
            activeId = link.id;
        }

    }

    if (activeId) {
        sb(activeId);

        var item = document.getElementById(activeId);
        if (item) {
            var parentDropdown = item.closest('.dropdown');
            if (parentDropdown) {
                var toggle = parentDropdown.querySelector('.dropdown-toggle');
                if (toggle) {
                    toggle.style.fontWeight = 'bold';
                    toggle.style.backgroundColor = '#1d4ed8';
                    toggle.style.borderRadius = '4px';
                }

            }

        }

    }

}

