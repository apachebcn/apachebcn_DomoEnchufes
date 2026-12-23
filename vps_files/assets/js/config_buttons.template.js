/*
 * Gestor de enchufes por WiFi
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_BUTTONS_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<form class='SL' method='POST'>" +
  "<script>cr_bt_s();</script>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>CONFIGURAR BOTONES</div></div>" +
  "{{BEEP_ON_BUTTON_ROW}}" +
  "{{BEEP_ON_BOOT_ROW}}" +
  "<div class='table-responsive cb-table-wrapper'>" +
  "<table class='custom-table cb-table'>" +
  "  <thead class='thead-dark'>" +
  "  <tr>" +
  "    <th>Nº</th>" +
  "    <th>Activo</th>" +
  "    <th>Nombre Botón/Enchufe</th>" +
  "    <th>Encender estos enchufes<br>con pulsación larga (1-12)</th>" +
  "    <th>Encender (ON)</th>" +
  "    <th>Apagar (OFF)</th>" +
  "  </tr>" +
  "  </thead>" +
  "  <tbody>{{BUTTON_ROWS}}</tbody>" +
  "</table>" +
  "</div>" +
  "</div>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>CONFIGURAR BOTÓN APAGAR</div></div>" +
  "<div class='cb-legend'>Pulsación corta: apaga todo.<br>" +
  "Pulsación larga: apaga todo excepto los siguientes enchufes</div>" +
  "<div class='table-responsive cb-table-wrapper'>" +
  "<table class='custom-table cb-table'>" +
  "  <thead class='thead-dark'>" +
  "  <tr>" +
  "    <th>Enchufes que se mantienen encendidos con pulsación larga</th>" +
  "  </tr>" +
  "  </thead>" +
  "  <tbody><tr><td class='tdc'>{{BUTTON_OFF_KEEP_ON_ROW}}</td></tr></tbody>" +
  "</table>" +
  "</div>" +
  "</div>" +
  "</form>";
