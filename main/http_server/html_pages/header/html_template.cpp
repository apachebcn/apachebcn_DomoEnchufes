/**
 * @file        main.cpp
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Termostato diferencial' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#include "VERSION.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1


const char* html_template__header =
"<!DOCTYPE html>"
"<html lang='es-ES'>"
"<head>"
"<meta charset=\"UTF-8\">"
"<meta name='viewport' content='width=device-width, initial-scale=1'>"
"<meta name='title' content='%TITLE%'>"
"<link rel='icon' href=\"" VPS_ASSETS("/images/favicon.ico") "\">"
"<title>DOMOENCHUFES WEBSERVER - %TITLE%</title>"
// CSS crítico inline: el navegador pinta el HTML antes de que lleguen los css
// del VPS, así que sin esto se ve la página sin zoom (más grande) y luego
// "salta" al tamaño final. Debe coincidir con base.css.
"<style>"
"html{background:#0f172a}"
"body{margin:0;padding:20px;background:#0f172a;color:#f8fafc;font-family:system-ui,-apple-system,sans-serif}"
".content{zoom:70%}"
"@media (min-width:768px){"
".content{width:fit-content;min-width:min(100%,1100px);max-width:clamp(1100px,94vw,2400px);margin-left:auto;margin-right:auto}"
"#page-root{width:fit-content;max-width:100%;min-width:1000px;margin-left:auto;margin-right:auto}"
"}"
"#loading{display:none}"
"</style>"
"<link rel='stylesheet' href='https://cdn.jsdelivr.net/npm/bootstrap@4.3.1/dist/css/bootstrap.min.css'>"
"<link rel='stylesheet' href=\"" VPS_CSS("/base.css") "\">"
"<link rel='stylesheet' href=\"" VPS_CSS("/base.mobile.css") "\">"
"%PAGE_CSS_TAG%"
"<script src='https://code.jquery.com/jquery-3.3.1.slim.min.js'></script>"
"<script src='https://cdn.jsdelivr.net/npm/popper.js@1.14.7/dist/umd/popper.min.js'></script>"
"<script src='https://cdn.jsdelivr.net/npm/bootstrap@4.3.1/dist/js/bootstrap.min.js'></script>"
"<script>"
"window.PAGE_TITLE = `%TITLE%`;"
"window.BASE_HEADER_MODEL = {"
"title: `%TITLE%`,"
"displayOk: `%DisplayFlashMsgOk%`,"
"flashOk: `%FlashMsgOk%`,"
"displayError: `%DisplayFlashMsgError%`,"
"flashError: `%FlashMsgError%`"
"};"
"</script>"
"<script src=\"" VPS_JS("/base.js") "\"></script>"
"<script src=\"" VPS_JS("/base.header.template.js") "\"></script>"
"<script src=\"" VPS_JS("/base.header.js") "\"></script>"
"</head>"
"<body>"
"<div id='loading'><div class='spinner'></div></div>"
"<div class='content'>"
"<div id='global-header-shell'></div>"
"<script>"
"if (typeof renderBaseHeaderShell === 'function') {"
"renderBaseHeaderShell(window.BASE_HEADER_MODEL);"
"}"
"</script>"
"<div id='page-root'></div>"; // Contenedor del contenido de página (render por innerHTML, sin document.write)

#endif  // CONFIG_COMPILE_WITH_NETWORK