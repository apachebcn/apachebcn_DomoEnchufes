/*
 * DomoEnchufes Wifi Server
 * Autor: Pedro Reina Rojas <apachebcn@gmail.com>
 * (c) 2024-2026 Pedro Reina Rojas
 */
window.CONFIG_FIRMWARE_TEMPLATE = "" +
  "<div id='flashContainer'></div>" +
  "<div class='diagram-container'>" +
  "<div class='diagram-header'><div class='diagram-title'>Firmware</div></div>" +
  "Version actual: <b>{{VERSION}}</b><br><br>" +
  "Servidor OTA: <script>cr_t500('C_185','{{C185}}',1);</script><br>" +
  "Url Ota: <b>{{OTA_URL}}</b><br>" +
  "<br>" +
  "<button class='btn-action mg-b5' onclick='consultaOtaVersion()'>Consultar version OTA</button>" +
  "<br>" +
  "<button class='btn-action mg-b5' onclick='OtaUpdate()'>Actualizar firmware via OTA AHORA</button>" +
  "<br>" +
  "<h2>INFORMACION SOBRE ACTUALIZACION OTA</h2>" +
  "<p class='fw-muted'>" +
  "Este proceso descarga el firmware del servidor y lo actualiza de forma automatica.<br>" +
  "Esto tardara 1 o 2 minutos.<br>" +
  "El progreso del proceso se puede ver en el Serial desde el cable usb si se tiene acceso.<br><br>" +
  "Si no tienes acceso a la conexion por cable usb para ver el progreso de la descarga, " +
  "puedes esperar varios segundos, y despues comprobar el numero de version " +
  "coincide con el del servidor Ota.<br>" +
  "</p>" +
  "<!-- <div class='diagram-footer'></div> -->" +
  "</div>";
