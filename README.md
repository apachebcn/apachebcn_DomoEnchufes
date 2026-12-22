# DomoEnchufes

Control remoto de enchufes, pensado para la oficina, mediante una placa de
relés gobernada por un ESP32.
La lógica del proyecto consiste en instalar un enchufe por cada relé, de modo que cada enchufe se pueda encender y apagar de
forma independiente.

Cada relé (y por tanto cada enchufe) también se puede programar con horario para encenderse y apagarse automáticamente, y todo se puede controlar y configurar desde el wifi.

El proyecto consta de 2 placas pcbs.
Una placa pcb para conectar el esp32 con los relés. (la idea es tenerlo debajo de la mesa con los relés y el cableado, porque no es necesario tener acceso de forma directa ni visibilidad a esta placa)
Otra placa pcb de interfaz donde estarán los pulsadores para activar/desactivar los enchufes, y leds de testigo para saber que enchufes están encendidos y apagados.

Foto de pcb *Principal*:

![](Readme_pictures/foto_pcb_main.jpg)
![](Readme_pictures/foto_pcb_main_2.jpg)

Foto de pcb *Interfaz*:

![](Readme_pictures/foto_pcb_interfaz.jpg)<br>
_Esta pcb se conecta a la pcb principal con un cable RJ-45_<br>
_Los botones los personaliza el propio usuario con las cubiertas desmontables, con una plantilla disponible en el directorio raiz (plantilla-interfaz-botones.ods)._

# Webserver

La web del ESP32 permite controlar y configurar los enchufes desde cualquier navegador
conectado a la misma red. Las páginas se sirven desde el VPS y consultan el ESP32 por WiFi.

- **HOME**: estado de cada enchufe, tiempo encendido, encendido/apagado individual,
  pulsación larga y `APAGAR TODO`. Los valores se actualizan automáticamente cada 5 s.
- **BOTONES**: nombre de cada enchufe, botones que se activan con la pulsación larga,
  temporizadores de encendido/apagado y pitido del panel.
- **SISTEMA**: configuración de red, seguridad, depuración, actualización OTA,
  tests de hardware e información del dispositivo.

![](Readme_pictures/web-home.png)
![](Readme_pictures/web-config-buttons.png)
![](Readme_pictures/web-ota-update.png)

## Firmware

ESP32 con ESP-IDF (>= 6.0) y webserver propio. Las páginas (HTML/CSS/JS) no se
guardan en el ESP32: se sirven desde un servidor VPS, al igual que las
actualizaciones OTA.

Se configura por dos vías:

- **Web**: `BOTONES` y `SISTEMA` (`RED`, `SEGURIDAD`, `DEBUG`, `FIRMWARE`,
  `TESTS HARDWARE`, `INFORMACIÓN`).
- **Puerto serie (USB, 115200 baudios)**: `CONFIG SET/GET`, `EPROM SAVE`,
  `VERSION`, `OTA UPDATE`, `HELP`, etc. Ver
  [Configuración por USB](#configuración-por-usb-puerto-serie).

Las URLs del servidor de assets y del OTA son configurables en tiempo de
ejecución (`CFG_VPS_SERVER_ASSETS` y `CFG_OTA_URL`), sin recompilar.

## Configuración por USB (puerto serie)

El log y el intérprete de comandos comparten la UART a **115200 baudios**
([print_uart.cpp](main/print_uart/print_uart.cpp)).
Conecta el ESP32 por USB y abre un monitor serie (con arduino ide, esp32 idf, o con aplicaciones como putty)

Comandos disponibles (no distinguen mayúsculas; `HELP`, `AYUDA` o `INFO` muestran la lista):

| Comando | Descripción |
|---|---|
| `VERSION` | Versión del firmware instalada |
| `CONFIG GET {var}` / `CONFIG GETID {id}` | Valor de una variable (por nombre o por ID) |
| `CONFIG SET {var}={valor}` / `CONFIG SETID {id}={valor}` | Asignar valor |
| `CONFIG LIST [texto]` / `CONFIG EXTENDLIST [texto]` | Listar variables (detalle completo con `EXTENDLIST`) |
| `EPROM SAVE` | Guardar la configuración en NVS |
| `EPROM RELOAD` | Descartar cambios no guardados |
| `EPROM CLEAR` / `EPROM CLEAR KEEP NETWORK` | Valores de fábrica (el segundo conserva la red) |
| `WIFI STATUS` / `WIFI SCAN` / `WIFI CONNECT` / `WIFI DISCONNECT` | Estado y control del WiFi |
| `OTA VERSION` / `OTA UPDATE` | Versión publicada en el servidor OTA / descargar e instalar |
| `LOG GENERAL {0-4}` / `LOG NETWORK {0-4}` | Nivel de log |
| `TEST TASKS` / `TEST RELAYS` / `TEST LEDS` | Pruebas de hardware de relés y LEDs |
| `MEMFREE` / `REBOOT` | Memoria libre / reiniciar |

Ejemplo: cambiar la red y los servidores de assets y OTA.

```bash
CONFIG SET CFG_NETWORK_WIFI_SSID=MiRed
CONFIG SET CFG_NETWORK_WIFI_PASSWORD=MiClave
CONFIG SET CFG_VPS_SERVER_ASSETS=http://midominio.com/assets
CONFIG SET CFG_OTA_URL=http://midominio.com
EPROM SAVE
REBOOT
```

`EPROM SAVE` es obligatorio: sin él, los cambios se pierden al apagar.
`EPROM RELOAD` descarta los cambios no guardados.

## Migrar los assets si el servidor deja de funcionar

Las páginas web (HTML/CSS/JS) **no viven en el ESP32**: se descargan del servidor de assets.
Si ese servidor cae, el ESP32 sigue funcionando (botones, relés, NTP y OTA), pero la web se
ve sin estilos y puede devolver errores 404. No hace falta recompilar: basta con publicar los
assets en otro sitio y apuntar el ESP32 a la nueva URL.

Los assets están versionados en este repositorio, en `vps_files/assets/`, así que siempre hay
una copia desde la que partir.

1. Sube el contenido de `vps_files/assets/` a un hosting con FTP/SFTP, de forma que quede
   accesible como `http://tu-dominio.com/assets/` (con `css/`, `js/`, `images/` y `cfg/`
   dentro).
2. Comprueba en el navegador que `http://tu-dominio.com/assets/js/base.js` devuelve código
   y no un 404.
3. Apunta el ESP32 a la nueva URL por USB y guarda:

```bash
CONFIG SET CFG_VPS_SERVER_ASSETS=http://tu-dominio.com/assets
EPROM SAVE
REBOOT
```

Reglas y comprobaciones:

- Sin `/` final. La base **incluye** `assets`: el firmware añade `/css/...` y `/js/...`.
- También se puede cambiar desde la web en `SISTEMA → RED → SERVIDORES (VPS)`, pero solo si
  los assets actuales aún cargan (si no, hay que usar el puerto serie).
- Para comprobar el valor: `CONFIG GET CFG_VPS_SERVER_ASSETS` y la página
  `SISTEMA → INFORMACIÓN` (muestra `Assets Url` y `Firmware Url`).

Si además quieres mantener el OTA, sube `Firmware.bin` y `Firmware.version.txt` a
`<servidor>/ota/` y configura `CFG_OTA_URL` (solo la base, sin `/ota` ni `/` final):

```bash
CONFIG SET CFG_OTA_URL=http://tu-dominio.com
EPROM SAVE
REBOOT
```

El OTA del ESP32 descarga por **HTTP**, no admite `https`. Si usas Hestia/nginx, las
plantillas y la configuración de caché están en `vps_files/nginx/`; también existen
`vps_files/upload_vps_assets.sh` (subida de assets con `rsync`) y
`scripts/upload_firmware_server.py` (publicación del firmware).
