#include "webserver.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <string>
#include <map>
#include <vector>
#include <regex>
#include <cstring>
#include "esp_err.h"
#include "esp_http_server.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_netif.h"
#include "esp_system.h"
#include "esp_timer.h"

#include "print_uart/print_uart.h"
#include "wifi/wifi.h"
#include "webserver.h"
#include "common_functions.h"
#include "./custom/webserver_register_uri.h"
#include "config_var/config_var.h"
#include "http_server/html_pages/header/html_template.h"
#include "tasks/tasks.h"
#include "VERSION.h"
#include "eprom/eprom.h"
#include "ntp/ntp.h"
#include "webserver_session.h"


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

std::string WebserverClass::formatBytesWithThousands(size_t value)
{
    std::string digits = std::to_string(value);
    std::string out;
    out.reserve(digits.size() + (digits.size() / 3));

    int count = 0;
    for (int i = static_cast<int>(digits.size()) - 1; i >= 0; --i)
    {
        out.push_back(digits[i]);
        count++;
        if (count == 3 && i > 0)
        {
            out.push_back('.');
            count = 0;
        }
    }

    std::reverse(out.begin(), out.end());
    return out;
}


WebserverClass Webserver;
WebserverClass::WebserverClass()
    : serverHandle(NULL), shutdownInProgress(false),
      lastPostBytes(0), lastPostExpected(0), lastPostFields(0)
{
    webserver_session_init();
}
WebserverClass::~WebserverClass()
{
	end();
}


bool WebserverClass::paramsOk()
{
    std::string enableStr = ConfigVar::getValueByName("CFG_NETWORK_WEBSERVER_ENABLE");
    std::string userStr   = ConfigVar::getValueByName("CFG_NETWORK_WEBSERVER_USER");
    std::string passStr   = ConfigVar::getValueByName("CFG_NETWORK_WEBSERVER_PASS");

    if (enableStr != "1")
    {
        printUartW(LOG_TAG, "Servidor web desactivado (%s)", enableStr.c_str());
        return false;
    }
    return true; // modo abierto permitido si user/pass vacíos
}


bool WebserverClass::isActive() 
{
    return (serverHandle != NULL);
}


void WebserverClass::start()
{
    if (isActive())
    {
        printUartW(LOG_TAG, "start(): ya activo");
        return;
    }
    if (!Wifi.getNetif())
    {
        printUartW(LOG_TAG, "Interfaz de red no lista");
        return;
    }
    printUartI(LOG_TAG, "Iniciando servidor web...");

    if (!paramsOk()) return;

    httpd_config_t config = HTTPD_DEFAULT_CONFIG();
    config.max_uri_handlers = CONFIG_HTTPD_MAX_URI_HANDLERS;
    config.stack_size = 12288;
    config.server_port = 80;
    config.lru_purge_enable = true;
    // Aislar el webserver en Core 0 (junto a WiFi): TLoop (sensores) usa Core 1
    // con prioridad 15, y así las lecturas nunca compiten por CPU con el web ni
    // el web retrasa las lecturas. HTTPD_DEFAULT_CONFIG usa tskNO_AFFINITY (puede
    // caer en Core 1); fijarlo a Core 0 garantiza el aislamiento.
    config.core_id = 0;

    if (serverHandle != NULL)
    {
        printUartI(LOG_TAG, "Parando Servidor web iniciado");

        httpd_stop(serverHandle);
        serverHandle = NULL;
    }

    esp_err_t err = httpd_start(&serverHandle, &config);
    if (err == ESP_OK)
    {
        printUartI(LOG_TAG, "Servidor web iniciado");
        register_uris(serverHandle);
    }
    else
    {
        printUartE(LOG_TAG, "Error al iniciar: %s", esp_err_to_name(err));
        serverHandle = NULL;
    }
}


void WebserverClass::end()
{
    if (shutdownInProgress || !isActive()) return;
    shutdownInProgress = true;
    esp_err_t err = httpd_stop(serverHandle);
    if (err == ESP_OK) printUartI(LOG_TAG, "Servidor detenido");
    else printUartE(LOG_TAG, "Error al detener: %s", esp_err_to_name(err));
    serverHandle = NULL;
    shutdownInProgress = false;
}


// --- Autenticación ---
bool WebserverClass::isUserLoggedIn(httpd_req_t* req)
{
    // Login estándar: sesión por cookie
    char token[WEBSERVER_SESSION_TOKEN_LEN + 1];
    if (webserver_session_from_request(req, token, sizeof(token)))
    {
        if (webserver_session_validate(token)) return true;
    }
    return false;
}

std::string WebserverClass::getReqVar(httpd_req_t* req, const std::string& varName)
{
    size_t qlen = httpd_req_get_url_query_len(req) + 1;
    char* qbuf = (char*)malloc(qlen);
    if (!qbuf)
    {
        printUartW("NETWORK", "getReqVar: No hay memoria para query buffer");
        return "";
    }
    std::string value;
    if (httpd_req_get_url_query_str(req, qbuf, qlen) == ESP_OK)
	{
        char value_buf[128];
        if (httpd_query_key_value(qbuf, varName.c_str(), value_buf, sizeof(value_buf)) == ESP_OK)
		{
            value = value_buf;
        }
    }
    free(qbuf);
    return urlDecode(value);
}


esp_err_t WebserverClass::redirectToUrl(httpd_req_t* req, const char* url)
{
    // Redirección HTTP básica.
    // httpd_resp_set_hdr NO copia el valor (solo guarda el puntero): con strings
    // dinámicos el puntero podía quedar colgado y el navegador acababa en rutas
    // corruptas (tipo /%01). Copiamos la URL a un buffer estático (el httpd de
    // ESP-IDF procesa una petición a la vez, así que es seguro compartirlo).
    static char location_buf[CONFIG_HTTPD_MAX_URI_LEN * 3 + 64];
    snprintf(location_buf, sizeof(location_buf), "%s", url ? url : "/");
    httpd_resp_set_status(req, "302 Found");
    httpd_resp_set_hdr(req, "Location", location_buf);
    httpd_resp_send(req, NULL, 0);
    return ESP_OK;
}


// --- Helpers de página ---
esp_err_t WebserverClass::isUserLoggedInOr401(httpd_req_t* req)
{
    if (!isUserLoggedIn(req))
    {
        printUartW(LOG_TAG, "⚠️ Acceso no autorizado a %s → redirigiendo a /login", req->uri);
        // Redirigir a /login guardando la página original (?redirect=) para
        // volver a ella tras validar el usuario, en vez de ir siempre al home.
        // req->uri es un array de tamaño fijo (nunca NULL); si está vacío -> "/".
        std::string uri = req->uri[0] ? req->uri : "/";
        size_t q = uri.find('?');
        if (q != std::string::npos) uri = uri.substr(0, q);
        std::string loginUrl = "/login?redirect=" + urlEncode(uri);
        redirectToUrl(req, loginUrl.c_str());
        // Devolver error para que el handler NO siga renderizando la página:
        // enviar el 302 y luego seguir escribiendo el body (302+200) corrompía
        // la conexión y el navegador acababa en rutas basura (tipo /%01).
        return ESP_FAIL;
    }
    return ESP_OK;
}


// --- Debug helpers ---
void WebserverClass::debugPageStart(const char* func_name, httpd_req_t* req)
{
    printUartD(LOG_TAG, "%s - [%s] - Entrando con %d bytes",
        req->uri, func_name, heap_caps_get_free_size(MALLOC_CAP_DEFAULT)
    );
}


void WebserverClass::debugPageEnd(const char* func_name, httpd_req_t* req)
{
    printUartD(LOG_TAG, "%s - [%s] - Saliendo con %d bytes",
        req->uri, func_name, heap_caps_get_free_size(MALLOC_CAP_DEFAULT)
    );
}

// --- Uptime y Config ---
std::string WebserverClass::getUptimeString()
{
    char buffer[100];
    uint64_t uptime_us = esp_timer_get_time();
    uint64_t uptime_sec = uptime_us / 1000000;
    uint32_t days    = uptime_sec / 86400;
    uint32_t hours   = (uptime_sec % 86400) / 3600;
    uint32_t minutes = (uptime_sec % 3600) / 60;
    uint32_t seconds = uptime_sec % 60;
    snprintf(buffer, sizeof(buffer),
             "Tiempo despierto: %lu dias, %lu horas, %lu minutos, %lu segundos.",
             days, hours, minutes, seconds);
    return std::string(buffer);
}


std::string WebserverClass::getConfig(const std::string& key)
{
    std::string name = key.substr(2);
    for (char c : name) if (!isdigit(c)) return "undefined";
    uint16_t mem_id = std::atoi(name.c_str());
    const char* configName = ConfigVar::getNameById(mem_id);
    if (mem_id <= 0 || !configName || configName[0] == '\0') return "undefined";
    return ConfigVar::getValueByIdOrUndefined(static_cast<int16_t>(mem_id));
}


std::map<std::string,std::string> WebserverClass::resolveCommonVarsFromTemplate(const std::string& template_text)
{
    std::map<std::string,std::string> vars;
    std::regex var_pattern(R"(%(C_[0-9]+)%)");
    std::smatch match;
    std::string::const_iterator search_start(template_text.cbegin());
    while (std::regex_search(search_start, template_text.cend(), match, var_pattern))
    {
        std::string key = match[1];
        if (vars.find(key) == vars.end() && key.rfind("C_",0)==0)
        {
            std::string value = getConfig(key);
            vars[key] = (value!="undefined") ? value : "";
        }
        search_start = match.suffix().first;
    }
    return vars;
}

// --- POST values ---

// httpd_req_recv() hace un único recv() del socket y puede devolver MENOS bytes de los
// pedidos: un POST de varios KB llega en varios segmentos TCP (MSS ~1460 B) y antes se
// descartaba entero. Aquí se lee en bucle hasta completar content_len.
static bool readPostBody(httpd_req_t* req, std::string& body, size_t total_len)
{
    static const int MAX_TIMEOUTS = 5;

    body.clear();
    body.reserve(total_len);

    char buf[512];
    size_t remaining = total_len;
    int timeouts = 0;

    while (remaining > 0)
    {
        size_t chunk = (remaining < sizeof(buf)) ? remaining : sizeof(buf);
        int received = httpd_req_recv(req, buf, chunk);

        if (received == HTTPD_SOCK_ERR_TIMEOUT)
        {
            if (++timeouts > MAX_TIMEOUTS) return false;
            continue;
        }
        if (received <= 0) return false;

        body.append(buf, received);
        remaining -= received;
    }

    return true;
}


bool WebserverClass::setPostValues(httpd_req_t* req, bool taskNotify)
{
    size_t total_len = req->content_len;

    lastPostBytes = 0;
    lastPostExpected = total_len;
    lastPostFields = 0;

    if (total_len == 0 || total_len > MAX_POST_SIZE)
    {
        printUart("EEE POST descartado: content_len=%u (MAX_POST_SIZE=%u)",
                  (unsigned)total_len, (unsigned)MAX_POST_SIZE);
        return false;
    }

    std::string raw_str;
    if (!readPostBody(req, raw_str, total_len))
    {
        lastPostBytes = raw_str.size();
        printUart("EEE POST incompleto: leídos %u de %u bytes",
                  (unsigned)raw_str.size(), (unsigned)total_len);
        return false;
    }

    lastPostBytes = raw_str.size();

    // Campos admitidos:
    //   C_<id>=valor     -> por id de configuración (páginas históricas)
    //   N_<NOMBRE>=valor -> por nombre de variable: el id deja de importar, así
    //                       se pueden renumerar ids sin tocar el JS.
    // Si llega el mismo valor por ambos caminos, gana N_ (se procesa después).
    std::map<int,std::string> latest_values;
    std::map<std::string,std::string> named_values;

    const char* cursor = raw_str.c_str();
    while (*cursor)
    {
        const char* eq = strchr(cursor,'=');
        if (!eq) break;
        std::string key(cursor, eq - cursor);
        const char* val_start = eq + 1;
        const char* amp = strchr(val_start,'&');
        size_t val_len = amp ? static_cast<size_t>(amp - val_start) : strlen(val_start);
        std::string value(val_start, val_len);
        cursor = amp ? amp + 1 : val_start + val_len;
        if (key.size() >= 2 && key[0] == 'C' && key[1] == '_')
        {
            latest_values[std::atoi(key.c_str() + 2)] = value;
        }
        else if (key.size() > 2 && key[0] == 'N' && key[1] == '_')
        {
            named_values[key.substr(2)] = value;
        }
    }

    struct PostField
    {
        std::string key;        // "C_55" / "N_CFG_INTERFACE_ENABLE" (para el log)
        std::string name;       // nombre de la variable (vacío = id desconocido)
        std::string value;
    };

    std::vector<PostField> fields;
    fields.reserve(latest_values.size() + named_values.size());

    for (const auto& [id, value] : latest_values)
    {
        const char* configName = ConfigVar::getNameById(id);
        fields.push_back({"C_" + std::to_string(id),
                          (configName != nullptr) ? std::string(configName) : std::string(),
                          value});
    }
    for (const auto& [name, value] : named_values)
    {
        fields.push_back({"N_" + name, name, value});
    }

    bool saved=false;

    for (const PostField& field : fields)
    {
        const std::string& key_no_prefix = field.key;
        const std::string& raw_value = field.value;
        const char* configName = field.name.c_str();

        if (field.name.empty())
        {
            printUartW(LOG_TAG, "Set post value, key unknown '%s'", key_no_prefix.c_str());
            continue;
        }

        uint8_t configType = ConfigVar::getTypeByName(configName);
        std::string value_str(raw_value);

        if (configType == CONFIG_VALUE_TYPE_BOOLEAN)
        {
            value_str = (value_str == "1") ? "1" : "0";
        }
        else if (configType == CONFIG_VALUE_TYPE_INTEGER)
        {
            if (!std::all_of(value_str.begin(), value_str.end(), ::isdigit))
            {
                value_str = "0";
            }
        }
        else if (configType == CONFIG_VALUE_TYPE_STRING)
        {
            if (value_str.find('%') != std::string::npos || value_str.find('+') != std::string::npos)
            {
                std::string decoded = urlDecode(value_str);
                value_str = decoded;
            }
        }
        else if (configType == CONFIG_VALUE_TYPE_TIME)
        {
            // Los navegadores codifican los ':' de <input type='time'> como %3A
            if (value_str.find('%') != std::string::npos || value_str.find('+') != std::string::npos)
            {
                std::string decoded = urlDecode(value_str);
                value_str = decoded;
            }
        }
        else
        {
            printUartE(LOG_TAG, "%s [%s] Tipo desconocido", key_no_prefix.c_str(), configName);
            continue;
        }

        int16_t configId = ConfigVar::getIdByName(configName);
        if (configId < 0)
        {
            printUartE(LOG_TAG, "%s [%s] No encontrado", key_no_prefix.c_str(), configName);
            continue;
        }

        printUartD(LOG_TAG, "CCC Guardando: %s [%s - %d] = %s", key_no_prefix.c_str(), configName, configId, value_str.c_str());
        ConfigVar::setValueByName(configName, value_str);
        saved = true;
    }

    lastPostFields = fields.size();

    // Resumen siempre visible: sirve para detectar POST truncados o incompletos
    // (los campos que faltan en el navegador no llegan al ESP32).
    printUart("CCC POST: %u bytes (content_len %u), %u campos recibidos, %s",
              (unsigned)lastPostBytes, (unsigned)lastPostExpected,
              (unsigned)lastPostFields, saved ? "guardado" : "NO guardado");

    if (saved)
	{
        // CFG_DATE: registrar la fecha/hora local de este guardado (junto a
        // CFG_ID). No está en configVarBeforeSave() porque config_var.cpp es
        // compartido con otros proyectos.
        ConfigVar::setValueByName("CFG_DATE", Ntp.getLocalTimeString());
        ConfigVar::save();
    }
    return saved;
}

std::string WebserverClass::getLastPostInfo() const
{
    if (lastPostExpected == 0) return "";
    return std::to_string(lastPostBytes) + "/" + std::to_string(lastPostExpected) + " B, " +
           std::to_string(lastPostFields) + " valores";
}

// ====================== CABECERAS ANTI-CACHÉ ======================
// Fuerza al navegador a no cachear las respuestas dinámicas (HTML/JSON).
// OJO: httpd_resp_set_hdr NO copia las cadenas (solo guarda el puntero), por
// eso se usan literales estáticos, que viven durante toda la vida del programa.
void WebserverClass::setNoCacheHeaders(httpd_req_t* req)
{
    httpd_resp_set_hdr(req, "Cache-Control", "no-cache, no-store, must-revalidate");
    httpd_resp_set_hdr(req, "Pragma", "no-cache");
    httpd_resp_set_hdr(req, "Expires", "0");
}

// ====================== FUNCIÓN CENTRAL DE ENVÍO POR CHUNKS ======================

esp_err_t WebserverClass::sendHtmlChunked(httpd_req_t* req, const std::string& html)
{
    setNoCacheHeaders(req);
    httpd_resp_set_type(req, "text/html");
    size_t offset = 0;
    while (offset < html.size())
	{
        size_t chunk_size = WEBSERVER_SIZE_CHUNK;
        if (offset + chunk_size > html.size()) chunk_size = html.size() - offset;
        httpd_resp_send_chunk(req, html.c_str() + offset, chunk_size);
        offset += chunk_size;
    }
    httpd_resp_send_chunk(req, NULL, 0);
    return ESP_OK;
}

// ====================== PÁGINA ESTÁNDAR CON CHUNKING ======================
esp_err_t WebserverClass::handleStandardConfigPostPage(
    httpd_req_t* req,
    const char* template_body,
    const std::string& title,
    const std::map<std::string,std::string>& extra_vars,
    const std::function<std::map<std::string,std::string>()>& post_save_vars
)
{
    debugPageStart("render_page", req);
    if (isUserLoggedInOr401(req) != ESP_OK)
	{
        debugPageEnd("render_page", req);
        return ESP_FAIL;
    }

    // Página dinámica: no permitir que el navegador la cachee
    setNoCacheHeaders(req);

    // Resultado del guardado (solo en POST)
    bool postSaved = false;
    if (req->method == HTTP_POST)
	{
        postSaved = setPostValues(req, false);
    }

    // ---- 1. Construir mapa de variables SIN concatenar nada ----
    std::map<std::string, std::string> vars;

    // Mensajes flash del header (por defecto ocultos). Solo se muestran tras un
    // POST de guardado en páginas de configuración (con botón Guardar).
    vars["FlashMsgOk"] = "";
    vars["DisplayFlashMsgOk"] = "none";
    vars["FlashMsgError"] = "";
    vars["DisplayFlashMsgError"] = "none";
    if (req->method == HTTP_POST && strncmp(req->uri, "/config_", 8) == 0)
	{
        if (postSaved)
		{
            vars["FlashMsgOk"] = "Guardado correctamente (" + std::to_string(lastPostFields) + " valores).";
            vars["DisplayFlashMsgOk"] = "block";
        }
		else
		{
            // Se indica lo recibido para poder distinguir un POST truncado
            // (content_len > bytes leídos) de un fallo de guardado.
            vars["FlashMsgError"] = "Error al guardar la configuración (recibidos " +
                                    std::to_string(lastPostBytes) + " de " +
                                    std::to_string(lastPostExpected) + " bytes, " +
                                    std::to_string(lastPostFields) + " valores).";
            vars["DisplayFlashMsgError"] = "block";
        }
    }

    // Variables fijas comunes
    vars["TITLE"] = title.empty() ? "" : title;
    // CSS propio de la página: lo pone cada html_page.cpp en extra_vars. Va en el
    // <head> estático para que cargue antes del render (si se inyecta por JS la
    // página se pinta sin estilos y "salta" al aplicarse).
    vars["PAGE_CSS_TAG"] = "";
    vars["VERSION"] = versionGetDisplay();
    vars["START_FROM"] = getUptimeString();
    vars["C_50"] = ConfigVar::getValueByIdOrUndefined(50);
    // Hora local sincronizada por NTP (línea del footer; '--' hasta sincronizar)
    {
        std::string ntpTime = Ntp.getLocalTimeString();
        vars["NTP_TIME_LINE"] = ntpTime.empty()
            ? "Hora local: --<br>"
            : ("Hora local: " + ntpTime + "<br>");
    }

    // Añadir variables extra (las que se pasan en el argumento)
    for (auto& kv : extra_vars)
	{
        vars[kv.first] = kv.second;
    }

    // Variables que dependen del resultado del guardado: se calculan aquí, después
    // de setPostValues(), para que la página muestre los valores recién guardados.
    if (post_save_vars)
	{
        for (auto& kv : post_save_vars())
		{
            vars[kv.first] = kv.second;
        }
    }

    // ---- 2. Detectar placeholders C_* en el body (sin concatenar) ----
    // Pasamos el body a resolveCommonVarsFromTemplate para que detecte %C_*% y los añada a vars
    // Pero resolveCommonVarsFromTemplate espera un string completo y devuelve un mapa.
    // Así que creamos un mapa temporal con los placeholders del body y los fusionamos.
    // [2026-08-15] Bloque {} para liberar el mapa temporal nada más fusionarlo.
    {
        std::map<std::string, std::string> bodyVars = resolveCommonVarsFromTemplate(template_body);
        for (auto& kv : bodyVars)
		{
            // Solo añadimos si no existe ya (para no sobreescribir variables fijas o extra)
            if (vars.find(kv.first) == vars.end())
			{
                vars[kv.first] = kv.second;
            }
        }
    }

    // ---- 3. Enviar HEADER (reemplazando placeholders) ----
    // [2026-08-15] Bloque {} para liberar el string nada más enviarlo: así no se
    // acumulan header+body en heap a la vez (menos pico de RAM al renderizar).
    {
        std::string header = html_template__header;
        for (auto& kv : vars)
		{
            size_t p = 0;
            std::string token = "%" + kv.first + "%";
            while ((p = header.find(token, p)) != std::string::npos)
			{
                header.replace(p, token.size(), kv.second);
                p += kv.second.size();
            }
        }
        size_t offset = 0;
        while (offset < header.size())
		{
            size_t chunk_size = WEBSERVER_SIZE_CHUNK;
            if (offset + chunk_size > header.size()) chunk_size = header.size() - offset;
            httpd_resp_send_chunk(req, header.c_str() + offset, chunk_size);
            offset += chunk_size;
        }
    }

    // ---- 4. Enviar BODY (reemplazando placeholders) ----
    // [2026-08-15] Bloque {} para liberar el string nada más enviarlo.
    {
        std::string body = template_body;
        for (auto& kv : vars)
		{
            size_t p = 0;
            std::string token = "%" + kv.first + "%";
            while ((p = body.find(token, p)) != std::string::npos)
			{
                body.replace(p, token.size(), kv.second);
                p += kv.second.size();
            }
        }
        size_t offset = 0;
        while (offset < body.size())
		{
            size_t chunk_size = WEBSERVER_SIZE_CHUNK;
            if (offset + chunk_size > body.size()) chunk_size = body.size() - offset;
            httpd_resp_send_chunk(req, body.c_str() + offset, chunk_size);
            offset += chunk_size;
        }
    }

    // Cerrar el div .content abierto en el header (antes lo cerraba el footer).
    httpd_resp_send_chunk(req, "</div>", 6);

    httpd_resp_send_chunk(req, NULL, 0);
    debugPageEnd("render_page", req);
    return ESP_OK;
}


#endif // CONFIG_COMPILE_WITH_NETWORK