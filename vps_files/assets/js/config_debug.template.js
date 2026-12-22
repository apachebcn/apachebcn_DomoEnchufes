/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_DEBUG_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>CONFIGURACION</div></div>" +
  "<button class='btn-action mb-2 bc-g mg-r4' onclick='r1()'>Borrar configuracion</button>" +
  "<button class='btn-action mb-2 bc-g mg-r4' onclick='r2()'>Borrar configuracion(mantener red)</button>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +

  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>TESTS</div></div>" +
  "<button class='btn-action mb-2 bc-g mg-r4' onclick='r3()'>Reboot</button>" +
  "{{INHIBIT_RELAYS}}" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +

  "<form class='SL' method='post' id='dbgCfgForm'>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>MODULE LOGS</div></div>" +
  "<script>cr_bt_s();</script>" +
  "<div class='table-responsive' style='margin-top:10px'>" +
  "<table class='custom-table' border='1' cellspacing='4' cellpadding='4'>" +
  "<thead>" +
  "<tr>" +
  "<th>Nombre</th>" +
  "<th>Ninguno</th>" +
  "<th>Error<br><span class='ld'>solo Error</span></th>" +
  "<th>Warning<br><span class='ld'>Warning + Error</span></th>" +
  "<th>Info<br><span class='ld'>Info + Warning + Error</span></th>" +
  "<th>Debug<br><span class='ld'>Debug + Info + Warning + Error</span></th>" +
  "</tr>" +
  "</thead>" +
  "<tbody>{{LOGGER_ROWS}}</tbody>" +
  "</table>" +
  "</div>" +
  "<div class='diagram-footer'>" +
  "Los logs tienen salida en el puerto serie del ESP32" +
  "</div>" +
  "</div>" +

  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>BUTTON LOGS</div></div>" +
  "<script>cr_bt_s();</script>" +
  "<div class='table-responsive' style='margin-top:10px'>" +
  "<table class='custom-table' border='1' cellspacing='4' cellpadding='4'>" +
  "<thead>" +
  "<tr>" +
  "<th>Botón</th>" +
  "<th>Ninguno</th>" +
  "<th>Error<br><span class='ld'>solo Error</span></th>" +
  "<th>Warning<br><span class='ld'>Warning + Error</span></th>" +
  "<th>Info<br><span class='ld'>Info + Warning + Error</span></th>" +
  "<th>Debug<br><span class='ld'>Debug + Info + Warning + Error</span></th>" +
  "</tr>" +
  "</thead>" +
  "<tbody>{{BUTTON_LOGGER_ROWS}}</tbody>" +
  "</table>" +
  "</div>" +
  "<div class='diagram-footer'>" +
  "Cada cambio de estado del botón: presionado, presionado largo y soltado." +
  "<br>Con cualquier botón en <b>Debug</b> se añaden las trazas de los buses " +
  "(SHIFTBUS y RELAYS), una sola vez por cambio." +
  "</div><br>" +
  "</div>" +
  "</form>";
