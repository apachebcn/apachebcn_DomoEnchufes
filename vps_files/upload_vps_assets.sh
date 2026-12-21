#!/bin/bash

set -euo pipefail

# Directorio del script y fichero de configuración (vps_files/config/server.txt)
SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SERVER_TXT="${SCRIPT_DIR}/config/server.txt"

# Primero: tomar valores desde el entorno (si están exportadas)
VPS_HOST="${VPS_HOST:-}"
VPS_USER="${VPS_USER:-}"
VPS_HOST_PATH="${VPS_HOST_PATH:-}"
VPS_PORT="${VPS_PORT:-}"

# Si existe vps_files/config/server.txt, leer claves KEY=VALUE (comentarios # ignorados)
if [ -f "${SERVER_TXT}" ]; then
	while IFS='=' read -r key val; do
		# Trim spaces
		key="$(echo "${key}" | tr -d '[:space:]')"
		# Ignore comments or invalid lines
		case "$key" in
			''|\#*) continue ;;
		esac
		# Remove surrounding quotes and possible CR
		val="$(echo "${val}" | sed -e 's/^\s*"//' -e 's/"\s*$//' -e "s/^\s*'//" -e "s/'\s*$//" -e 's/\r$//')"
		case "$key" in
			VPS_HOST)
				: ${VPS_HOST:=${val}}
				;;
			VPS_USER)
				: ${VPS_USER:=${val}}
				;;
			VPS_HOST_PATH)
				: ${VPS_HOST_PATH:=${val}}
				;;
			VPS_PORT)
				: ${VPS_PORT:=${val}}
				;;
			# Backwards-compat: support keys used by upload_firmware_server.py
			UPLOAD_REMOTE_HOST)
				: ${VPS_HOST:=${val}}
				;;
			UPLOAD_REMOTE_USER)
				: ${VPS_USER:=${val}}
				;;
			UPLOAD_REMOTE_PORT)
				: ${VPS_PORT:=${val}}
				;;
			UPLOAD_REMOTE_PATH)
				: ${VPS_HOST_PATH:=${val}}
				;;
		esac
	done < <(grep -E '^[A-Z0-9_]+=.*' "${SERVER_TXT}" || true)
fi

# Valores por defecto finales si aún no están fijados
: ${VPS_HOST}
: ${VPS_USER}
: ${VPS_HOST_PATH}
: ${VPS_PORT}

echo "Sincronizando la carpeta assets con el VPS ${VPS_USER}@${VPS_HOST}:${VPS_HOST_PATH} (puerto ${VPS_PORT})..."

if [ -z "${VPS_HOST}" ] || [ -z "${VPS_USER}" ]; then
	echo "ERROR: VPS_HOST y VPS_USER deben estar definidos (o exportados en el entorno o en ${SERVER_TXT})."
	exit 1
fi

# Sincronizamos la carpeta assets (css/, js/, images/) con ssh y puerto personalizado
rsync -avz --progress -e "ssh -p ${VPS_PORT}" assets/ "${VPS_USER}@${VPS_HOST}:${VPS_HOST_PATH}"

echo "¡Subida completada!"
