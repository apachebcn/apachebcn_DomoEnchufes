# Scripts del firmware

Scripts de apoyo para compilar, flashear, exportar y publicar el firmware.
Los scripts de Python y `export_build_files.py` pueden ejecutarse desde cualquier
directorio: calculan la raíz del proyecto a partir de su propia ubicación.

## Requisito común: ESP-IDF

Los scripts que usan `idf.py` leen la ruta de ESP-IDF desde
[`config/esp32path.txt`](config/esp32path.txt). Si el fichero falta o la ruta no
resuelve a un directorio con `export.sh`/`export.fish`/`export.ps1`/`export.bat`,
el script muestra el error y se detiene.

Puedes partir de [`config/esp32path.txt.example`](config/esp32path.txt.example).
El valor puede ser la propia raíz de ESP-IDF (la carpeta que contiene
`export.sh`) o una carpeta que la contenga (p. ej. `$HOME/esp` si ESP-IDF está
en `$HOME/esp/esp-idf`). Admite:

- `~` y variables de entorno: `$HOME/esp/esp-idf`, `${HOME}/esp/esp-idf`
- comodines: `$HOME/esp/esp*`, `/opt/esp-idf-*`

Según la shell detectada se carga el export correspondiente
(`EXPORT_SCRIPT_NAMES`): `export.sh`, `export.fish`, `export.ps1` o `export.bat`.

---

## `build_and_flash.py`

Compila el firmware, lo flashea por USB y abre el monitor serie.

```bash
python3 scripts/build_and_flash.py
python3 scripts/build_and_flash.py -p /dev/ttyUSB0
python3 scripts/build_and_flash.py --port /dev/ttyACM0
```

Pasos:

1. Comprueba que exista `scripts/config/esp32path.txt` y carga el entorno ESP-IDF.
3. Ejecuta `idf.py build`.
4. Ejecuta `idf.py [-p PUERTO] flash monitor`.

Puerto serie:

- `-p` / `--port` en la línea de comandos.
- Variables de entorno `ESP32_PORT` o `ESPPORT`.
- Fichero opcional `scripts/config/esp32port.txt` (primera línea no comentario).
- Si no se indica ninguno, `idf.py` lo autodetecta.

Para salir del monitor serie: `Ctrl+]`.

Solo necesita [`config/esp32path.txt`](config/esp32path.txt).
No requiere `ota_server.txt`.

---

## `build_and_upload_to_ota_server.py`

Compila el firmware y lo publica en el servidor OTA.

```bash
python3 scripts/build_and_upload_to_ota_server.py
```

Pasos:

1. Comprueba que existan `scripts/config/esp32path.txt`,
   `scripts/config/ota_server.txt` y `scripts/config/firmware_name.txt`.
2. Carga el entorno ESP-IDF y lee la configuración del servidor.
3. Ejecuta `idf.py fullclean` (controlado por `apply_fullclean = True`) y
   `idf.py build`.
4. Copia `build/<firmware_name>.bin` a `build/Firmware.bin`, comprueba que contiene
   la versión de `VERSION.h` y genera `build/Firmware.version.txt`.
5. Sube `Firmware.bin` y `Firmware.version.txt` por `rsync` (SSH) a
   `<UPLOAD_REMOTE_OTA_PATH>/<OTA_SERVER_PATH>`.
6. Muestra la URL pública del firmware.

Variables ajustables al inicio del script:

- `only_print_variables = True`: muestra las variables detectadas y termina sin
  compilar ni subir.
- `apply_fullclean = False`: omite `idf.py fullclean` antes de compilar.
- `force_upload_without_version_check = True`: permite subir aunque el binario no
  contenga la versión esperada (solo para diagnosticar un falso negativo).

### `scripts/config/ota_server.txt`

Copia [`config/ota_server.txt.example`](config/ota_server.txt.example) y rellena
los datos (admite líneas `KEY=VALUE` y comentarios `#`):

```ini
UPLOAD_REMOTE_HOST=XX.XXX.XXX.XXX
UPLOAD_REMOTE_USER=XXXXXXXXXX
UPLOAD_REMOTE_PORT=XX
UPLOAD_REMOTE_OTA_PATH="/ruta/remota/del/servidor"
```

También se pueden definir como variables de entorno; tienen prioridad sobre el
fichero: `UPLOAD_REMOTE_HOST`, `UPLOAD_REMOTE_USER`, `UPLOAD_REMOTE_PORT` y
`UPLOAD_REMOTE_OTA_PATH`.

Requiere `rsync`, `ssh` y `python3` disponibles.

---

## `export_build_files.py`

Empaqueta en `build/export/` los binarios para flashear/distribuir y genera los
ficheros de información. Es un script de Bash aunque su extensión sea `.py`.

```bash
bash scripts/export_build_files.py
./scripts/export_build_files.py
```

Requiere:

- `scripts/config/esp32path.txt` para cargar el entorno ESP-IDF.
- `scripts/config/firmware_name.txt` con el nombre del firmware.
- Haber compilado antes (`build/flasher_args.json` y los binarios en `build/`).

Salida:

- `build/export/<firmware_name>.bin`
- `build/export/bootloader.bin`
- `build/export/partition-table.bin`
- `build/export/ota_data_initial.bin`
- `build/export/INFO/Firmware.version.txt`
- `build/export/INFO/PARTICIONES.txt`
- `build/export/INFO/readme.txt`

La carpeta `build/export/` se elimina y se vuelve a crear en cada ejecución.

---

## `esp_idf_env.py`

Módulo compartido por los scripts anteriores; no hace falta ejecutarlo a mano.
Contiene:

- `EXPORT_SCRIPT_NAMES`: nombres de los scripts de export de ESP-IDF.
- `setup_esp_idf_environment()`: resuelve `esp32path.txt` (con `~`, variables y
  comodines), detecta la shell y carga el entorno del export correspondiente.
- `run_idf_command()`: ejecuta `idf.py` con el entorno cargado y la terminal
  heredada.
- Modo CLI para scripts de shell:

```bash
python3 scripts/esp_idf_env.py --write-env-exports /tmp/env_exports.sh
```

Escribe las sentencias `export`/`unset` necesarias para aplicar el entorno
ESP-IDF en la shell actual. Lo usa `export_build_files.py`.

---

## `fix_permission.sh`

Corrige permisos dentro del proyecto:

- Directorios: `755`
- Ficheros: `644`
- Scripts `*.sh` y `*.py`: `+x`

```bash
cd scripts
./fix_permission.sh
```

Ejecútalo **desde** la carpeta `scripts/`: el script usa `find ..`, por lo que
desde otra ubicación afectaría a la carpeta padre equivocada.

---

## Ficheros de configuración

| Fichero | Obligatorio en | Descripción |
|---|---|---|
| [`config/esp32path.txt`](config/esp32path.txt) | `build_and_flash.py`, `build_and_upload_to_ota_server.py`, `export_build_files.py` | Ruta de ESP-IDF; admite `~`, variables y comodines |
| [`config/firmware_name.txt`](config/firmware_name.txt) | `build_and_upload_to_ota_server.py`, `export_build_files.py` | Nombre del binario del firmware; debe coincidir con `project(<nombre>)` en `CMakeLists.txt` |
| [`config/ota_server.txt`](config/ota_server.txt) | `build_and_upload_to_ota_server.py` | Credenciales SSH y ruta remota OTA |
| [`config/esp32port.txt`](config/esp32port.txt) | No (opcional) | Puerto serie para `build_and_flash.py` |

Para los scripts que localizan el binario, crea `config/firmware_name.txt` a partir
de [`config/firmware_name.txt.example`](config/firmware_name.txt.example) con el
nombre del proyecto, por ejemplo:

```text
domoenchufes
```

Este nombre se usa para localizar `build/<firmware_name>.bin` y nombrar el
binario exportado.

Los ficheros reales de `config/` no se versionan (ver `.gitignore`); usa los
`*.example` como plantilla.
