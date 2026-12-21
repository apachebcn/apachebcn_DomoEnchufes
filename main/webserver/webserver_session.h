/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-16
 * @license     MIT License
 *
 * @details
 * Gestión de sesiones de login por cookie para el webserver (login estándar).
 * Las sesiones se persisten en NVS (namespace "tms_sessions") para sobrevivir
 * a reinicios del ESP32: tras un reboot la sesión sigue válida (el contador de
 * inactividad se reinicia al arrancar). El timeout real de 12 h lo impone el
 * servidor en cada petición, por lo que la cookie del navegador puede tener
 * una vida larga sin comprometer la seguridad.
 */
#pragma once

#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <string>
#include "esp_http_server.h"

#define WEBSERVER_SESSION_COOKIE_NAME        "TMS_SESSION"
#define WEBSERVER_SESSION_TOKEN_LEN          32     // 16 bytes aleatorios en hex -> 32 caracteres
#define WEBSERVER_SESSION_TIMEOUT_MS         (999999999ULL)  // Infinito: no expira hasta logout
// Vida larga de la cookie en el navegador: no hay timeout de inactividad.
// El servidor solo invalida la sesión cuando el usuario hace logout.
#define WEBSERVER_SESSION_COOKIE_MAX_AGE_SEC (30U * 24U * 3600U)  // 30 días

// Inicializa (limpia) el almacén de sesiones. Llamar una vez al arrancar.
bool webserver_session_init(void);

// Crea una sesión nueva y escribe su token en out_token (>= TOKEN_LEN+1 bytes).
bool webserver_session_create(char* out_token, size_t out_size);

// Valida un token. Renueva su timestamp de última actividad si es válido.
bool webserver_session_validate(const char* token);

// Destruye la sesión asociada a token (si existe).
void webserver_session_destroy(const char* token);

// Extrae el token de sesión de la cookie de la petición (si la trae).
bool webserver_session_from_request(httpd_req_t* req, char* out_token, size_t out_size);

// Construye el VALOR de la cabecera Set-Cookie. Con token==NULL o max_age==0,
// construye una cabecera que BORRA la cookie.
// IMPORTANTE: httpd_resp_set_hdr NO copia el string (solo guarda el puntero), así
// que la std::string devuelta debe seguir viva cuando se envíe la respuesta.
std::string webserver_session_build_cookie(const char* token, uint32_t max_age_sec);

#endif  // CONFIG_COMPILE_WITH_NETWORK
