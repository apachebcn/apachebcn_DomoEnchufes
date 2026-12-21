/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_SECURITY_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<form class='SL' method='POST'>" +
  "<script>cr_bt_s();</script>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>Acceso webserver</div></div>" +
  "<table class='custom-table'>" +
  "<tr><td>Usuario</td><script>cr_t500('C_310','{{C310}}',1);</script></tr>" +
  "<tr><td>Contrasena</td><script>cr_t500('C_320','{{C320}}',1);</script></tr>" +
  "</table>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +
  "<div class='diagram-container'>" +
  "<h1>API</h1>" +
  "<table class='custom-table'>" +
  "<tr><td>API Key</td><script>cr_t500('C_190','{{C190}}',1);</script></tr>" +
  "</table>" +
  "<p class='api-help'>" +
  "<b>GET</b> (consultar estado): <code>http://192.168.0.25/get?apikey={{APIKEY}}</code><br>" +
  "<b>SET</b> (cambiar estado): <code>http://192.168.0.25/set?apikey={{APIKEY}}&amp;1=1&amp;2=0&amp;3=1</code><br>" +
  "En SET, cada <code>N=valor</code> corresponde al enchufe N (1-12): <code>1</code> = encender y <code>0</code> = apagar. " +
  "<br>En el ejemplo, <code>1=1&amp;2=0&amp;3=1</code> enciende los enchufes 1 y 3 y apaga el 2.<br>" +
  "Ambos devuelven el estado en JSON: <code>{\"1\":1,\"2\":0,...}</code>" +
  "</p>" +
  "</div>" +
  "</form>";
