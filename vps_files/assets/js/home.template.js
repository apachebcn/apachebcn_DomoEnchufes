/*
 * Gestor de enchufes por WiFi
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.HOME_TEMPLATE = "" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>ENCHUFES<span class='refresh-time' id='home-updated-at'></span></div></div>" +
  "<div class='table-responsive'>" +
  "<table class='custom-table home-plugs-table'>" +
  "  <thead class='thead-dark'>" +
  "  <tr><th>Nº</th><th>Enchufe</th><th>Estado</th><th>Tiempo ON</th><th>Acción</th></tr>" +
  "  </thead>" +
  "  <tbody id='home-plugs-root'>{{PLUGS}}</tbody>" +
  "</table>" +
  "</div>" +
  "<div class='home-all-off-wrap'>" +
  "<button type='button' class='SL home-all-off-btn' id='home-all-off-btn' data-no-loading>APAGAR TODO</button>" +
  "</div>" +
  "<div class='home-refresh-note'>Los valores se actualizan automáticamente cada 5 segundos.</div>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>";
