#!/usr/bin/env python3
"""Compila, flashea y abre el monitor serie del firmware."""

import os
import sys

# ─────────────────────────────────────────────────────────────
# 📁 RUTA RAÍZ DEL PROYECTO
# ─────────────────────────────────────────────────────────────
SCRIPT_DIR = os.path.dirname(os.path.abspath(__file__))
PROJECT_ROOT = os.path.dirname(SCRIPT_DIR)
CONFIG_DIR = os.path.join(SCRIPT_DIR, 'config')
ESP32PATH_FILE = os.path.join(CONFIG_DIR, 'esp32path.txt')
ESP32PORT_FILE = os.path.join(CONFIG_DIR, 'esp32port.txt')

if SCRIPT_DIR not in sys.path:
    sys.path.insert(0, SCRIPT_DIR)

from esp_idf_env import (
    read_first_config_line,
    run_idf_command,
    setup_esp_idf_environment,
)

# ─────────────────────────────────────────────────────────────
# 🎯 CONFIGURACIÓN GENERAL
# ─────────────────────────────────────────────────────────────

# Si True, ejecuta 'idf.py fullclean' antes de compilar para forzar un build
# limpio y evitar binarios obsoletos.
apply_fullclean = False

# Puerto serie: --port/-p, variable ESP32_PORT/ESPPORT o fichero opcional
# scripts/config/esp32port.txt. Si no se indica, idf.py lo autodetecta.


def check_required_config_files():
    """Comprueba que exista el fichero de configuración necesario."""
    if not os.path.isfile(ESP32PATH_FILE):
        print("\n❌ ERROR: Falta el fichero de configuración:")
        print(f"   - {ESP32PATH_FILE}")
        print("   Crea el fichero en scripts/config/ antes de ejecutar el script.\n")
        sys.exit(1)


def resolve_port():
    """Obtiene el puerto serie desde la línea de comandos, entorno o config."""
    args = sys.argv[1:]
    port = None

    i = 0
    while i < len(args):
        arg = args[i]
        if arg in ('-p', '--port'):
            if i + 1 >= len(args):
                print(f"❌ ERROR: Falta el puerto después de {arg}.")
                sys.exit(1)
            port = args[i + 1]
            break
        if arg.startswith('--port='):
            port = arg.split('=', 1)[1]
            break
        i += 1

    if not port:
        port = os.environ.get('ESP32_PORT') or os.environ.get('ESPPORT')
    if not port and os.path.isfile(ESP32PORT_FILE):
        port = read_first_config_line(ESP32PORT_FILE)

    if port:
        port = os.path.expandvars(os.path.expanduser(port.strip()))
    return port or None


def main():
    check_required_config_files()
    setup_esp_idf_environment()

    port = resolve_port()

    if apply_fullclean:
        print("\n\r🧹 Limpiando build anterior (idf.py fullclean)...")
        run_idf_command(["fullclean"], cwd=PROJECT_ROOT)

    print("\n\r🔨 Compilando firmware (idf.py build)...")
    run_idf_command(["build"], cwd=PROJECT_ROOT)

    flash_monitor_args = []
    if port:
        print(f"\n\r🔌 Puerto serie: {port}")
        flash_monitor_args += ["-p", port]
    else:
        print("\n\r🔌 Puerto serie: autodetección de idf.py")

    flash_monitor_args += ["flash", "monitor"]
    print("\n\r🔥 Flasheando y abriendo el monitor serie (Ctrl+] para salir)...")
    run_idf_command(flash_monitor_args, cwd=PROJECT_ROOT)

    print("\n\r✅ Proceso completado.")


if __name__ == '__main__':
    main()
