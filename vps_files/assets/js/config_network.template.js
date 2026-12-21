/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_NETWORK_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<script>function htmlScanWifi(){" +
  "  r('/webserver_api?action=scan_wifi',true,false," +
  "    function(content_html){" +
  "      var el=document.getElementById('scan_wifi_content');" +
  "      if(el) el.innerHTML=content_html;" +
  "    }" +
  "  );" +
  "}</script>" +
  "<form class='SL' method='POST'>" +
  "<script>cr_bt_s();</script>" +
  "<div class='diagram-container'>" +
    "<div class='diagram-header'><div class='diagram-title'>IP DINAMICA</div></div>" +
    "Hostname: <script>cr_t200('C_130','{{C130}}',1);</script>" +
    "<table class='custom-table'>" +
      "<thead class='thead-dark'><tr>" +
      "  <td>Usar IP fija</td>" +
      "  <td>Activado:<script>cr_bs1('C_140','{{C140}}',0);</script></td>" +
      "</tr></thead>" +
      "<tr><td>Ip</td><script>cr_t200('C_150','{{C150}}',1);</script></tr>" +
      "<tr><td>Mascara</td><script>cr_t200('C_160','{{C160}}',1);</script></tr>" +
      "<tr><td>Gateway</td><script>cr_t200('C_170','{{C170}}',1);</script></tr>" +
      "<tr><td>Dns</td><script>cr_t200('C_180','{{C180}}',1);</script></tr>" +
    "</table>" +
    "<p class='cr b'>Si la modificacion hace que el termostato quede fuera de la red, " +
    "quedara inaccesible y tendras que configurarlo desde la conexion USB</p>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +
  "<div class='diagram-container'>" +
    "<div class='diagram-header'><div class='diagram-title'>HORA (NTP)</div></div>" +
    "<table class='custom-table'>" +
      "<tr><td>Activar sincronización de hora</td>" +
      "  <script>cr_bs1('C_181','{{C181}}',1);</script></tr>" +
      "<tr><td>Servidor NTP</td><script>cr_t200('C_182','{{C182}}',1);</script></tr>" +
      "<tr><td>Zona horaria</td><td class='tdc'>{{TZ_SELECT}}</td></tr>" +
    "</table>" +
    "<p>Estado: <b>{{NTP_STATUS}}</b>" +
    "&nbsp;&nbsp;Hora local: <b>{{NTP_TIME}}</b></p>" +
    "<p class='text-italic'>Zonas horarias de todo el mundo, agrupadas por región.</p>" +
    "<p class='text-italic'>Las que tienen cambio de hora (España, Reino Unido, EE.UU., Canadá, Chile, Australia, " +
    "Nueva Zelanda...) ajustan verano/invierno automáticamente; las que indican " +
    "'sin DST' o 'UTC fijo' no cambian.</p>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +
  "<div class='diagram-container'>" +
    "<div class='diagram-header'><div class='diagram-title'>SERVIDORES (VPS)</div></div>" +
    "<table class='custom-table'>" +
      "<tr><td>Servidor de assets</td><script>cr_t500('C_184','{{C184}}',1);</script></tr>" +
      "<tr><td>Servidor OTA</td><script>cr_t500('C_185','{{C185}}',1);</script></tr>" +
    "</table>" +
    "<p class='text-italic'>URLs base de css/js y de las actualizaciones OTA, sin '/' final. " +
    "Si se dejan vacías, se usan los valores por defecto del firmware.</p>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +
  "<div class='diagram-container'>" +
    "<div class='diagram-header'><div class='diagram-title'>Red Actual</div></div>" +
    "<div class='fw-network-box'>{{WI}}</div>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>" +
  "</form>" +
  "<div class='diagram-container'>" +
    "<div class='diagram-header'>" +
    "  <div class='diagram-title'>Scan wifi " +
    "    <button class='SL pl-2 pr-2' onclick='htmlScanWifi()' id='btn_scan_wifi'>Scan</button>" +
    "  </div>" +
    "</div>" +
    "<div id='scan_wifi_content' class='fw-network-scan-box'></div>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>";