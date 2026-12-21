/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Termostato diferencial' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <cstdarg>
#include <cstdio>
#include <string>
#include <cstring>
#include <algorithm>
#include "esp_netif.h"
#include "esp_http_client.h"
#include "esp_crt_bundle.h"

#include "print_uart/print_uart.h"
#include "./http_client.h"

static constexpr uint32_t HTTP_CLIENT_LOCK_TIMEOUT_MS = 5000;
static constexpr int HTTP_CLIENT_REQUEST_TIMEOUT_MS = 8000;



SemaphoreHandle_t HttpClientOperation::httpClientSemaphore = NULL;
portMUX_TYPE HttpClientOperation::httpSemMux = portMUX_INITIALIZER_UNLOCKED;
uint32_t HttpClientOperation::activeKey = 0;
char HttpClientOperation::http_client_buffer_send[HTTP_CLIENT_MAX_SEND] = {0};


HttpClientOperation::HttpClientOperation()
{
}

HttpClientOperation::~HttpClientOperation() {}


HttpClientOperation& HttpClientOperation::getInstance()
{
    static HttpClientOperation instance;
    return instance;
}


uint32_t HttpClientOperation::getTimerNumeric() const
{
    return (uint32_t)xTaskGetTickCount();
}


bool HttpClientOperation::start(uint32_t key)
{
    const char* title = "HttpClientOperation::start";
    if (initialized)
    {
        printUartE(LOG_TAG, "%s-%d: HttpClientOperation::start: ya inicializado", title, key);
        return false;
    }
    initSemaphore();
    if (xSemaphoreTake(httpClientSemaphore, pdMS_TO_TICKS(HTTP_CLIENT_LOCK_TIMEOUT_MS)) == pdTRUE)
    {
        activeKey = key;
        http_client_buffer_send[0] = '\0';        response_body.clear();        printUartD(LOG_TAG, "%s-%d: HttpClientOperation::start: clave %u adquirida; buffer limpio", title, key);
        initialized = true;
        return true;
    }
    printUartE(LOG_TAG, "%s-%d: HttpClientOperation::start: timeout adquiriendo semáforo", title, key);
    return false;
}


bool HttpClientOperation::set(uint32_t key, const std::string& s)
{
    const char* title = "HttpClientOperation::set";
    if (!checkKey(key)) return false;
    size_t add = s.size();
    if (add >= sizeof(http_client_buffer_send))
    {
        printUartW(LOG_TAG, "%s-%d: std::string truncado; add=%u max=%u", title, key, (unsigned)add, (unsigned)sizeof(http_client_buffer_send));
        add = sizeof(http_client_buffer_send) - 1;
    }
    memcpy(http_client_buffer_send, s.data(), add);
    http_client_buffer_send[add] = '\0';
    return true;
}


bool HttpClientOperation::set(uint32_t key, const char* s)
{
    const char* title = "HttpClientOperation::set";
    if (!checkKey(key)) return false;
    if (!s)
    {
        http_client_buffer_send[0] = '\0';
        return true;
    }
    size_t add = strlen(s);
    if (add >= sizeof(http_client_buffer_send))
    {
        printUartW(LOG_TAG, "%s-%d: char* truncado; add=%u max=%u", title, key, (unsigned)add, (unsigned)sizeof(http_client_buffer_send));
        add = sizeof(http_client_buffer_send) - 1;
    }
    memcpy(http_client_buffer_send, s, add);
    http_client_buffer_send[add] = '\0';
    return true;
}


bool HttpClientOperation::append(uint32_t key, const char* s)
{
    const char* title = "HttpClientOperation::append";
    if (!checkKey(key)) return false;
    if (!s) return true;
    size_t cur = strlen(http_client_buffer_send);
    size_t add = strlen(s);
    if (cur + add >= sizeof(http_client_buffer_send))
    {
        printUartE(LOG_TAG, "%s-%d: truncado; cur=%u add=%u max=%u", title, key, (unsigned)cur, (unsigned)add, (unsigned)sizeof(http_client_buffer_send));
        add = sizeof(http_client_buffer_send) - 1 - cur;
    }
    memcpy(http_client_buffer_send + cur, s, add);
    http_client_buffer_send[cur + add] = '\0';
    return true;
}


bool HttpClientOperation::append(uint32_t key, const std::string& s)
{
    return append(key, s.c_str());
}


bool HttpClientOperation::appendf(uint32_t key, const char* fmt, ...)
{
    const char* title = "HttpClientOperation::appendf";
    if (!checkKey(key)) return false;
    if (!fmt) return true;
    size_t cur = strlen(http_client_buffer_send);
    size_t cap = sizeof(http_client_buffer_send);
    if (cur >= cap - 1)
    {
        printUartE(LOG_TAG, "%s-%d: sin espacio", title, key);
        return false;
    }
    va_list ap;
    va_start(ap, fmt);
    int16_t written = vsnprintf(http_client_buffer_send + cur, cap - cur, fmt, ap);
    va_end(ap);
    if (written < 0)
    {
        printUartE(LOG_TAG, "%s-%d: vsnprintf falló", title, key);
        return false;
    }
    if ((size_t)written >= cap - cur)
    {
        printUartE(LOG_TAG, "%s-%d: truncado; written=%d", title, key, written);
    }
    return true;
}


int16_t HttpClientOperation::getStatus(uint32_t key) const
{
    if (!checkKey(key)) return -1;
    return _status;
}


bool HttpClientOperation::getStatusOk(uint32_t key) const
{
    if (!checkKey(key)) return -1;
    return _status > 199 && _status < 300;
}


const char* HttpClientOperation::getBuffer(uint32_t key) const
{
    if (key != activeKey) return "";
    // Blindaje: devuelve la respuesta HTTP, que ahora vive en su propio buffer
    // (no comparte memoria con la URL de envío).
    return response_body.c_str();
}


bool HttpClientOperation::send(uint32_t key)
{
    const char* title = "HttpClientOperation::send";
    if (!checkKey(key))
    {
        printUartE(LOG_TAG, "No key");
        return false;
    }

    const char* url = http_client_buffer_send;
    if (!url || url[0] == '\0')
    {
        printUartE(LOG_TAG, "%s-%d: URL vacía", title, key);
        return false;
    }

    printUartD(LOG_TAG, "%s-%d: URL: %s", title, key, url);

    esp_http_client_config_t config = {};
    config.url = url;
    config.crt_bundle_attach = esp_crt_bundle_attach;
    config.buffer_size = HTTP_BUFFER_SIZE_RX;
    config.buffer_size_tx = HTTP_BUFFER_SIZE_TX;
    config.method = HTTP_METHOD_GET;
    config.timeout_ms = HTTP_CLIENT_REQUEST_TIMEOUT_MS;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (!client)
    {
        printUartE(LOG_TAG, "%s-%d: init falló", title, key);
        return false;
    }

    esp_err_t err = esp_http_client_open(client, 0);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "%s-%d: open falló: %s", title, key, esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return false;
    }

    int content_length = esp_http_client_fetch_headers(client);
    printUartD(LOG_TAG, "%s-%d: Content-Length: %d", title, key, content_length);

    // Blindaje: la respuesta se lee en su propio std::string, NUNCA sobre el
    // buffer de la URL (http_client_buffer_send). Esto evita que la respuesta
    // (o su parseo) corrompa la URL/parámetros del envío.
    response_body.clear();
    char chunk[256];
    int total_len = 0;
    while (true)
    {
        int read_len = esp_http_client_read(client, chunk, sizeof(chunk) - 1);
        if (read_len <= 0) break;
        chunk[read_len] = '\0';
        response_body.append(chunk, read_len);
        total_len += read_len;
        if ((int)response_body.size() >= (int)sizeof(http_client_buffer_send) - 1)
        {
            printUartW(LOG_TAG, "%s-%d: Respuesta truncada (%d bytes)", title, key, total_len);
            break;
        }
    }

    _status = esp_http_client_get_status_code(client);
    printUartD(LOG_TAG, "%s-%d: HTTP %d, read=%d bytes", title, key, _status, total_len);

    esp_http_client_close(client);
    esp_http_client_cleanup(client);

    printUartD(LOG_TAG, "%s-%d: Respuesta completa: %s", title, key, response_body.c_str());

    return true;
}


void HttpClientOperation::end(uint32_t key)
{
    const char* title = "HttpClientOperation::end";
    if (!checkKey(key)) return;
    activeKey = 0;
    // Blindaje: liberar la memoria heap de la respuesta al terminar la operación
    // (0 RAM residual entre envíos).
    std::string().swap(response_body);
    xSemaphoreGive(httpClientSemaphore);
    printUartD(LOG_TAG, "%s-%d: Fin", title, key);
    initialized = false;
}


void HttpClientOperation::initSemaphore()
{
    if (httpClientSemaphore == NULL)
    {
        portENTER_CRITICAL(&httpSemMux);
        if (httpClientSemaphore == NULL)
        {
            httpClientSemaphore = xSemaphoreCreateMutex();
        }
        portEXIT_CRITICAL(&httpSemMux);
        assert(httpClientSemaphore != NULL);
    }
}


bool HttpClientOperation::checkKey(uint32_t key) const
{
    const char* title = "HttpClientOperation::checkKey";
    if (key != activeKey)
    {
        printUartE(LOG_TAG, "%s-%d: clave inválida: %u, esperada %u", title, key, activeKey);
        return false;
    }
    return true;
}


#endif // CONFIG_COMPILE_WITH_NETWORK
