/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_INFO_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<div class='diagram-container'>" +
  "  <div class='diagram-header'><div class='diagram-title'>Información del Sistema</div></div>" +
  "  <div class='info-list'>" +
  "    <div class='info-item'><span class='info-label'>Firmware: </span>{{VERSION_TITLE}}</div>" +
  "    <div class='info-item'><span class='info-label'>Autor: </span>PEDRO REINA ROJAS (<a href='mailto:hola@pedroreinarojas.com'>hola@pedroreinarojas.com</a>)</div>" +
  "    <div class='info-item'><span class='info-label'>Tiempo despierto:</span> {{UPTIME}}</div>" +
  "    <div class='info-item'><span class='info-label'>Hora local:</span> {{LOCAL_TIME}}</div>" +
  "    <div class='info-item'><span class='info-label'>CFG_ID:</span> {{CFG_ID}}</div>" +
  "    <div class='info-item'><span class='info-label'>CFG_DATE:</span> {{CFG_DATE}}</div>" +
  "    <div class='info-item'><span class='info-label'>FREE MEM:</span> {{MEM}}</div>" +
  "  </div>" +
  "  <br>" +
  "  <div class='diagram-header'><div class='diagram-title'>Ubicación de ficheros</div></div>" +
  "  <div class='info-list'>" +
  "    <div class='info-item'><span class='info-label'>Firmware Url: </span>{{FILES_FIRMWARE}}</div>" +
  "    <div class='info-item'><span class='info-label'>Assets Url: </span>{{FILES_ASSETS}}</div>" +
  "  </div>" +
  "</div>";
