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
  "<div class='diagram-header'><div class='diagram-title'>BOTONES</div></div>" +
  "<p class='cb-legend'>" +
  "  <b>Propagar:</b> al mantener pulsado el botón se encienden los botones marcados." +
  "  <br><b>Encender / Apagar:</b> activar el temporizador, días (L M X J V S D) y hora (HH:MM, hora local)." +
  "</p>" +
  "{{BEEP_ON_BUTTON_ROW}}" +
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
  "</form>";
