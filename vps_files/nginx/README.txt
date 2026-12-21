Estos ficheros son las plantillas reales de configuración de nginx que se deben subir al VPS.
El motivo es que la configuración de nginx incluida por Hestia Panel en los dominios no define por sí sola
las reglas necesarias para mantener actualizados los activos del firmware, la OTA y los ficheros estáticos
(al evitar cachés obsoletas y desactivar open_file_cache en las rutas servidas desde disco).

CACHÉ DE LOS ASSETS (importante)
- nginx debe servir /assets/ con "Cache-Control: no-cache, must-revalidate"
  (el navegador revalida con ETag/Last-Modified y recibe 304 si no ha cambiado).
  NUNCA con "expires max": deja a los navegadores de los usuarios con el css/js
  viejo cacheado durante años.
- Las plantillas nginx que lo garantizan están en vps_files/nginx/ y se suben con
  upload_vps_nginx_templates.sh (hace backup, instala en Hestia y reconstruye los
  dominios; si falla, restaura automáticamente).
- Además el firmware añade "?v=<VERSION_BASENAME>" a cada URL de asset (macros
  VPS_ASSETS/VPS_CSS/VPS_JS de VERSION.h). Como las URLs cambian con cada versión de firmware,
  los navegadores descartan el css/js cacheado de versiones anteriores.
  -> Al publicar cambios en assets, sube también el firmware (OTA) para invalidar
     las cachés ya "envenenadas" de los usuarios.

OPEN_FILE_CACHE DE NGINX (importante)
- El nginx del VPS tiene "open_file_cache max=10000 inactive=30s" a nivel http
  (valid 60s). rsync NO reescribe los ficheros: los crea como temporal y los
  renombra, así que nginx se queda con el descriptor del inodo viejo y sigue
  sirviendo el contenido anterior hasta que caduca esa entrada.
- Síntoma típico: justo después de subir el firmware, "ota version" en el ESP32
  devuelve la versión ANTERIOR, y al cabo de un rato ya devuelve la correcta.
  (El navegador no lo notes: suele caer en otro worker sin esa entrada cacheada.)
- Por eso las plantillas de vps_files/nginx/ llevan "open_file_cache off;" en las
  locations que sirven desde disco (/assets/, /ota/ y estáticos). No quitarlo.

USO (upload_vps_nginx_templates.sh)
- El script está en vps_files/ (junto a upload_vps_assets.sh) y usa los datos de
  conexión de server.txt (VPS_HOST, VPS_USER, VPS_PORT y VPS_HOST_PATH).
- Toma el nombre de la plantilla del único *.tpl de esta carpeta (o NGINX_TEMPLATE),
  y el dominio/el usuario de Hestia de la cabecera de la plantilla y de
  VPS_HOST_PATH (/home/<usuario>/web/<dominio>/...). Se pueden forzar con
  HESTIA_USER y VPS_DOMAIN.
- Hace backup en /root/nginx-tpl-backup/, instala en
  /usr/local/hestia/data/templates/web/nginx/, aplica la plantilla al dominio
  (v-change-web-domain-proxy-tpl + v-rebuild-web-domain), valida con nginx -t y
  recarga. Si algo falla, restaura las plantillas del backup.
- Para ver qué haría sin tocar nada:  ./upload_vps_nginx_templates.sh --dry-run
