#!/bin/bash
#
# Instala las plantillas nginx de vps_files/nginx/ en el VPS (Hestia) y aplica
# la plantilla al dominio del webserver del ESP32.
#
# Qué hace (en el VPS, por ssh):
#   1. Copia las plantillas actuales a /root/nginx-tpl-backup/<plantilla>-<fecha>/
#   2. Instala <plantilla>.tpl y <plantilla>.stpl en
#      /usr/local/hestia/data/templates/web/nginx/
#   3. Asigna la plantilla al dominio (v-change-web-domain-proxy-tpl) y
#      reconstruye el dominio (v-rebuild-web-domain)
#   4. Valida la configuración (nginx -t) y recarga nginx
#   Si algo falla, restaura las plantillas del backup y deja el dominio como estaba.
#
# Datos de conexión en server.txt (mismo fichero que usa upload_vps_assets.sh):
#   VPS_HOST="..."        IP/host del VPS
#   VPS_USER="..."        usuario ssh (root, para poder usar las herramientas de Hestia)
#   VPS_PORT="..."        puerto ssh
#   VPS_HOST_PATH="..."   ruta del docroot; de ella se deducen usuario y dominio
#                         (/home/<usuario>/web/<dominio>/public_html/...)
#
# Se pueden sobrescribir por entorno: VPS_HOST, VPS_USER, VPS_PORT, VPS_HOST_PATH,
# HESTIA_USER, VPS_DOMAIN y NGINX_TEMPLATE (nombre sin .tpl/.stpl).
#
# Uso:
#   ./upload_vps_nginx_templates.sh            # sube e instala
#   ./upload_vps_nginx_templates.sh --dry-run  # solo muestra lo que haría
#
set -euo pipefail

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
NGINX_DIR="${SCRIPT_DIR}/nginx"
SERVER_TXT="${SCRIPT_DIR}/server.txt"

DRY_RUN=0

usage() {
	sed -n '2,30p' "${BASH_SOURCE[0]}" | sed -e 's/^# \{0,1\}//'
}

while [ $# -gt 0 ]; do
	case "$1" in
		-n|--dry-run) DRY_RUN=1 ;;
		-h|--help) usage; exit 0 ;;
		*) echo "ERROR: opción desconocida: $1" >&2; usage >&2; exit 1 ;;
	esac
	shift
done

# ---------------------------------------------------------------------------
# Configuración: primero entorno, después server.txt (KEY=VALUE, # comentarios)
# ---------------------------------------------------------------------------
VPS_HOST="${VPS_HOST:-}"
VPS_USER="${VPS_USER:-}"
VPS_HOST_PATH="${VPS_HOST_PATH:-}"
VPS_PORT="${VPS_PORT:-}"
HESTIA_USER="${HESTIA_USER:-}"
VPS_DOMAIN="${VPS_DOMAIN:-}"
NGINX_TEMPLATE="${NGINX_TEMPLATE:-}"

if [ -f "${SERVER_TXT}" ]; then
	while IFS='=' read -r key val; do
		key="$(echo "${key}" | tr -d '[:space:]')"
		case "$key" in
			''|\#*) continue ;;
		esac
		val="$(echo "${val}" | sed -e 's/^\s*"//' -e 's/"\s*$//' -e "s/^\s*'//" -e "s/'\s*$//" -e 's/\r$//')"
		case "$key" in
			VPS_HOST)      : ${VPS_HOST:=${val}} ;;
			VPS_USER)      : ${VPS_USER:=${val}} ;;
			VPS_HOST_PATH) : ${VPS_HOST_PATH:=${val}} ;;
			VPS_PORT)      : ${VPS_PORT:=${val}} ;;
			HESTIA_USER)   : ${HESTIA_USER:=${val}} ;;
			VPS_DOMAIN)    : ${VPS_DOMAIN:=${val}} ;;
			NGINX_TEMPLATE) : ${NGINX_TEMPLATE:=${val}} ;;
			# Compatibilidad con claves usadas por upload_firmware_server.py
			UPLOAD_REMOTE_HOST) : ${VPS_HOST:=${val}} ;;
			UPLOAD_REMOTE_USER) : ${VPS_USER:=${val}} ;;
			UPLOAD_REMOTE_PORT) : ${VPS_PORT:=${val}} ;;
			UPLOAD_REMOTE_PATH) : ${VPS_HOST_PATH:=${val}} ;;
		esac
	done < <(grep -E '^[A-Z0-9_]+=.*' "${SERVER_TXT}" || true)
fi

if [ -z "${VPS_HOST}" ] || [ -z "${VPS_USER}" ]; then
	echo "ERROR: VPS_HOST y VPS_USER deben estar definidos (en el entorno o en ${SERVER_TXT})." >&2
	exit 1
fi

# Usuario de Hestia: se deduce de /home/<usuario>/web/<dominio>/...
if [ -z "${HESTIA_USER}" ] && [ -n "${VPS_HOST_PATH}" ]; then
	HESTIA_USER="$(echo "${VPS_HOST_PATH}" | awk -F/ '$2=="home"{print $3}')"
fi

# Plantilla a instalar: se autodetecta si en nginx/ solo hay un .tpl
if [ -z "${NGINX_TEMPLATE}" ]; then
	mapfile -t found < <(cd "${NGINX_DIR}" && ls -1 *.tpl 2>/dev/null | sed 's/\.tpl$//')
	if [ "${#found[@]}" -ne 1 ]; then
		echo "ERROR: se esperaba exactamente un *.tpl en ${NGINX_DIR} (encontrados: ${#found[@]})." >&2
		echo "       Indica la plantilla con NGINX_TEMPLATE=<nombre>." >&2
		exit 1
	fi
	NGINX_TEMPLATE="${found[0]}"
fi

TPL_FILE="${NGINX_DIR}/${NGINX_TEMPLATE}.tpl"
STPL_FILE="${NGINX_DIR}/${NGINX_TEMPLATE}.stpl"
for f in "${TPL_FILE}" "${STPL_FILE}"; do
	if [ ! -f "${f}" ]; then
		echo "ERROR: no existe ${f}" >&2
		exit 1
	fi
done

# Dominio: VPS_DOMAIN (entorno/server.txt) > cabecera de la plantilla > VPS_HOST_PATH
if [ -z "${VPS_DOMAIN}" ]; then
	VPS_DOMAIN="$(sed -n 's/^# *Proxy template: *\([^ ]*\).*/\1/p' "${TPL_FILE}" | head -1)"
fi
PATH_DOMAIN=""
if [ -n "${VPS_HOST_PATH}" ]; then
	PATH_DOMAIN="$(echo "${VPS_HOST_PATH}" | awk -F/ '$2=="home"{print $5}')"
fi
if [ -z "${VPS_DOMAIN}" ]; then
	VPS_DOMAIN="${PATH_DOMAIN}"
fi
if [ -z "${HESTIA_USER}" ] || [ -z "${VPS_DOMAIN}" ]; then
	echo "ERROR: no se pudo deducir el usuario/dominio de Hestia." >&2
	echo "       Define HESTIA_USER y VPS_DOMAIN en ${SERVER_TXT} (o en el entorno)." >&2
	exit 1
fi
if [ -n "${PATH_DOMAIN}" ] && [ "${PATH_DOMAIN}" != "${VPS_DOMAIN}" ]; then
	echo "AVISO: VPS_HOST_PATH apunta a '${PATH_DOMAIN}', pero la plantilla es de '${VPS_DOMAIN}'." >&2
	echo "       Se aplicará a '${VPS_DOMAIN}'. Revisa VPS_HOST_PATH si no es lo esperado." >&2
	echo
fi

SSH_OPTS=(-p "${VPS_PORT:-22}")
REMOTE="${VPS_USER}@${VPS_HOST}"

echo "Plantilla......: ${NGINX_TEMPLATE}"
echo "Dominio Hestia.: ${VPS_DOMAIN} (usuario ${HESTIA_USER})"
echo "VPS............: ${REMOTE} (puerto ${VPS_PORT:-22})"
echo

if [ "${DRY_RUN}" = "1" ]; then
	echo "[dry-run] Se subirían ${TPL_FILE} y ${STPL_FILE}"
	echo "[dry-run] Se instalarían en /usr/local/hestia/data/templates/web/nginx/"
	echo "[dry-run] Se aplicaría al dominio con v-change-web-domain-proxy-tpl + v-rebuild-web-domain"
	exit 0
fi

# ---------------------------------------------------------------------------
# Script que se ejecuta en el VPS (por stdin, con bash -s)
#   $1 plantilla  $2 usuario Hestia  $3 dominio  $4 carpeta temporal
#   $5+ opcionales (para pruebas): dir de plantillas, dir de binarios de Hestia
#      y dir base de backups
# ---------------------------------------------------------------------------
read -r -d '' REMOTE_SCRIPT <<'REMOTE' || true
set -uo pipefail

TPL="$1"
HUSER="$2"
DOMAIN="$3"
TMP="$4"
HESTIA_TEMPLATES="${5:-/usr/local/hestia/data/templates/web/nginx}"
HESTIA_BIN="${6:-/usr/local/hestia/bin}"
BACKUP_ROOT="${7:-/root/nginx-tpl-backup}"
BACKUP_DIR="${BACKUP_ROOT}/${TPL}-$(date +%Y%m%d-%H%M%S)-$$"
INSTALLED=0

restore_and_exit() {
	code="$1"; shift
	echo "ERROR: $*" >&2
	if [ "$INSTALLED" = "1" ]; then
		echo "Restaurando plantillas anteriores desde $BACKUP_DIR ..."
		for f in "$TPL.tpl" "$TPL.stpl"; do
			if [ -f "$BACKUP_DIR/$f" ]; then
				cp -a "$BACKUP_DIR/$f" "$HESTIA_TEMPLATES/$f"
			else
				rm -f "$HESTIA_TEMPLATES/$f"
			fi
		done
		"$HESTIA_BIN/v-rebuild-web-domain" "$HUSER" "$DOMAIN" no >/dev/null 2>&1 || true
		nginx -t >/dev/null 2>&1 && nginx -s reload >/dev/null 2>&1 || true
		echo "Plantillas restauradas: el dominio sigue con la configuración anterior."
	fi
	exit "$code"
}

[ -d "$HESTIA_TEMPLATES" ] || restore_and_exit 10 "no existe $HESTIA_TEMPLATES (¿es un VPS con Hestia?)"
[ -f "$TMP/$TPL.tpl" ] || restore_and_exit 11 "falta $TMP/$TPL.tpl (¿falló la subida?)"
[ -f "$TMP/$TPL.stpl" ] || restore_and_exit 11 "falta $TMP/$TPL.stpl (¿falló la subida?)"

mkdir -p "$BACKUP_DIR" || restore_and_exit 12 "no se pudo crear $BACKUP_DIR"
for f in "$TPL.tpl" "$TPL.stpl"; do
	[ -f "$HESTIA_TEMPLATES/$f" ] && cp -a "$HESTIA_TEMPLATES/$f" "$BACKUP_DIR/"
done
echo "Backup en $BACKUP_DIR"

install -m 0644 "$TMP/$TPL.tpl" "$HESTIA_TEMPLATES/$TPL.tpl" || restore_and_exit 13 "fallo instalando $TPL.tpl"
INSTALLED=1
install -m 0644 "$TMP/$TPL.stpl" "$HESTIA_TEMPLATES/$TPL.stpl" || restore_and_exit 13 "fallo instalando $TPL.stpl"
echo "Plantillas instaladas en $HESTIA_TEMPLATES"

"$HESTIA_BIN/v-change-web-domain-proxy-tpl" "$HUSER" "$DOMAIN" "$TPL" \
	|| restore_and_exit 14 "v-change-web-domain-proxy-tpl falló"
"$HESTIA_BIN/v-rebuild-web-domain" "$HUSER" "$DOMAIN" no \
	|| restore_and_exit 15 "v-rebuild-web-domain falló"

nginx -t || restore_and_exit 16 "nginx -t falló con la plantilla nueva"
nginx -s reload || restore_and_exit 17 "nginx -s reload falló"

echo "OK: plantilla $TPL aplicada a $DOMAIN"
REMOTE

REMOTE_TMP=""
cleanup() {
	if [ -n "${REMOTE_TMP}" ]; then
		ssh "${SSH_OPTS[@]}" "${REMOTE}" "rm -rf '${REMOTE_TMP}'" >/dev/null 2>&1 || true
	fi
}
trap cleanup EXIT

REMOTE_TMP="$(ssh "${SSH_OPTS[@]}" "${REMOTE}" 'mktemp -d /tmp/nginx-tpl.XXXXXX')" || {
	echo "ERROR: no se pudo conectar por ssh a ${REMOTE}" >&2
	exit 1
}

echo "Subiendo plantillas a ${REMOTE}:${REMOTE_TMP} ..."
rsync -avz -e "ssh -p ${VPS_PORT:-22}" "${TPL_FILE}" "${STPL_FILE}" "${REMOTE}:${REMOTE_TMP}/"

echo "Instalando en el VPS ..."
ssh "${SSH_OPTS[@]}" "${REMOTE}" 'bash -s' -- \
	"${NGINX_TEMPLATE}" "${HESTIA_USER}" "${VPS_DOMAIN}" "${REMOTE_TMP}" <<<"${REMOTE_SCRIPT}"

echo "¡Plantillas nginx aplicadas!"
