/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-16
 * @license     MIT License
 *
 * @details
 * Implementación del almacén de sesiones en RAM (ver webserver_session.h).
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "webserver_session.h"

#include <cstring>
#include <cstdio>
#include <cstdint>
#include <climits>

#include "esp_random.h"
#include "esp_timer.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "print_uart/print_uart.h"


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

// Hasta 8 navegadores/dispositivos a la vez; si se llena se expulsa la sesión
// con actividad más antigua. Las sesiones se persisten en NVS.
#define WEBSERVER_SESSION_MAX_SESSIONS 8
#define WEBSERVER_SESSION_TOKEN_BYTES  16    // 16 bytes -> 32 chars hex
#define WEBSERVER_SESSION_NVS_NAMESPACE "tms_sessions"

typedef struct {
    bool     used;
    char     token[WEBSERVER_SESSION_TOKEN_LEN + 1];
    int64_t  last_used_ms;
} webserver_session_t;

static webserver_session_t s_sessions[WEBSERVER_SESSION_MAX_SESSIONS];
static bool s_initialized = false;


static void hex_encode(const uint8_t* data, size_t len, char* out)
{
    static const char hex[] = "0123456789abcdef";
    for (size_t i = 0; i < len; i++)
    {
        out[i * 2]     = hex[(data[i] >> 4) & 0x0F];
        out[i * 2 + 1] = hex[data[i] & 0x0F];
    }
    out[len * 2] = '\0';
}


static bool token_is_valid(const char* token)
{
    if (!token) return false;
    size_t len = strlen(token);
    if (len != WEBSERVER_SESSION_TOKEN_LEN) return false;
    for (size_t i = 0; i < len; i++)
    {
        char c = token[i];
        if (!((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f'))) return false;
    }
    return true;
}


// ---- Persistencia en NVS (las sesiones sobreviven a reinicios del ESP32) ----
// OJO: solo se escribe en flash al CREAR/DESTRUIR sesión (login/logout), NUNCA
// en validate() (el panel web sondea con frecuencia y desgastaría la flash).
// Al arrancar se restauran los tokens y se reinicia el contador de inactividad.

static void persist_sessions(void)
{
    nvs_handle_t handle;
    if (nvs_open(WEBSERVER_SESSION_NVS_NAMESPACE, NVS_READWRITE, &handle) != ESP_OK)
    {
        printUartE(LOG_TAG, "No se pudo abrir NVS para persistir sesiones");
        return;
    }
    nvs_erase_all(handle);  // reescribe el conjunto completo (idempotente)
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
    {
        if (s_sessions[i].used)
        {
            char key[16];
            snprintf(key, sizeof(key), "tok_%d", i);
            nvs_set_str(handle, key, s_sessions[i].token);
        }
    }
    nvs_commit(handle);
    nvs_close(handle);
}

static void load_sessions(void)
{
    nvs_handle_t handle;
    if (nvs_open(WEBSERVER_SESSION_NVS_NAMESPACE, NVS_READONLY, &handle) != ESP_OK)
        return;

    int64_t now_ms = esp_timer_get_time() / 1000;
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
    {
        char key[16];
        snprintf(key, sizeof(key), "tok_%d", i);

        size_t len = 0;
        if (nvs_get_str(handle, key, NULL, &len) != ESP_OK || len != WEBSERVER_SESSION_TOKEN_LEN + 1)
            continue;

        char token[WEBSERVER_SESSION_TOKEN_LEN + 1];
        if (nvs_get_str(handle, key, token, &len) != ESP_OK)
            continue;
        if (!token_is_valid(token))
            continue;

        s_sessions[i].used = true;
        strncpy(s_sessions[i].token, token, WEBSERVER_SESSION_TOKEN_LEN);
        s_sessions[i].token[WEBSERVER_SESSION_TOKEN_LEN] = '\0';
        s_sessions[i].last_used_ms = now_ms;  // inactividad de 12 h medida desde el arranque
    }
    nvs_close(handle);
}


bool webserver_session_init(void)
{
    memset(s_sessions, 0, sizeof(s_sessions));
    s_initialized = true;
    load_sessions();

    int restored = 0;
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
        if (s_sessions[i].used) restored++;

    printUartI(LOG_TAG, "Sesiones webserver iniciadas (%d slots, sin timeout, %d restauradas)",
               WEBSERVER_SESSION_MAX_SESSIONS,
               restored);
    return true;
}


bool webserver_session_create(char* out_token, size_t out_size)
{
    if (!s_initialized || !out_token || out_size < WEBSERVER_SESSION_TOKEN_LEN + 1) return false;

    uint8_t bytes[WEBSERVER_SESSION_TOKEN_BYTES];
    esp_fill_random(bytes, sizeof(bytes));
    hex_encode(bytes, WEBSERVER_SESSION_TOKEN_BYTES, out_token);
    out_token[WEBSERVER_SESSION_TOKEN_LEN] = '\0';

    // Buscar hueco libre; si no hay, expulsar la sesión con actividad más antigua
    int free_slot = -1;
    int oldest_slot = -1;
    int64_t oldest_ms = INT64_MAX;
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
    {
        if (!s_sessions[i].used)
		{
			free_slot = i;
			break;
		}
        if (s_sessions[i].last_used_ms < oldest_ms)
        {
            oldest_ms = s_sessions[i].last_used_ms;
            oldest_slot = i;
        }
    }
    int slot = (free_slot >= 0) ? free_slot : oldest_slot;
    if (slot < 0) return false;

    s_sessions[slot].used = true;
    strncpy(s_sessions[slot].token, out_token, WEBSERVER_SESSION_TOKEN_LEN);
    s_sessions[slot].token[WEBSERVER_SESSION_TOKEN_LEN] = '\0';
    s_sessions[slot].last_used_ms = esp_timer_get_time() / 1000;
    persist_sessions();
    return true;
}


bool webserver_session_validate(const char* token)
{
    if (!s_initialized || !token_is_valid(token)) return false;

    int64_t now_ms = esp_timer_get_time() / 1000;
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
    {
        if (s_sessions[i].used && strcmp(s_sessions[i].token, token) == 0)
        {
            if (now_ms - s_sessions[i].last_used_ms > (int64_t)WEBSERVER_SESSION_TIMEOUT_MS)
            {
                s_sessions[i].used = false;  // sesión expirada
                return false;
            }
            s_sessions[i].last_used_ms = now_ms;  // renovar actividad
            return true;
        }
    }
    return false;
}


void webserver_session_destroy(const char* token)
{
    if (!s_initialized || !token) return;
    for (int i = 0; i < WEBSERVER_SESSION_MAX_SESSIONS; i++)
    {
        if (s_sessions[i].used && strcmp(s_sessions[i].token, token) == 0)
        {
            s_sessions[i].used = false;
            persist_sessions();
            return;
        }
    }
}


bool webserver_session_from_request(httpd_req_t* req, char* out_token, size_t out_size)
{
    if (!req || !out_token || out_size < WEBSERVER_SESSION_TOKEN_LEN + 1) return false;

    char cookie_header[256];
    if (httpd_req_get_hdr_value_str(req, "Cookie", cookie_header, sizeof(cookie_header)) != ESP_OK)
        return false;

    const char* name = WEBSERVER_SESSION_COOKIE_NAME "=";
    const char* p = strstr(cookie_header, name);
    while (p)
    {
        // Evitar que sea sufijo de otro nombre (ej: XTMS_SESSION)
        if (p == cookie_header || *(p - 1) == ';' || *(p - 1) == ' ')
        {
            const char* start = p + strlen(name);
            const char* end = start;
            while (*end && *end != ';' && *end != ' ' && *end != '\r' && *end != '\n') end++;

            size_t len = end - start;
            if (len == WEBSERVER_SESSION_TOKEN_LEN)
            {
                strncpy(out_token, start, WEBSERVER_SESSION_TOKEN_LEN);
                out_token[WEBSERVER_SESSION_TOKEN_LEN] = '\0';
                return true;
            }
        }
        p = strstr(p + 1, name);
    }
    return false;
}


std::string webserver_session_build_cookie(const char* token, uint32_t max_age_sec)
{
    if (token && max_age_sec > 0)
    {
        char hdr[160];
        snprintf(hdr, sizeof(hdr), "%s=%s; Path=/; HttpOnly; SameSite=Lax; Max-Age=%u",
                 WEBSERVER_SESSION_COOKIE_NAME, token, (unsigned)max_age_sec);
        return std::string(hdr);
    }
    else
    {
        // Borrar cookie: Max-Age=0
        return std::string(WEBSERVER_SESSION_COOKIE_NAME)
             + "=; Path=/; HttpOnly; SameSite=Lax; Max-Age=0";
    }
}

#endif  // CONFIG_COMPILE_WITH_NETWORK
