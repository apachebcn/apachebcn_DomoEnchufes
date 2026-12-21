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

#if CONFIG_COMPILE_WITH_NETWORK

#include <string>
#include <cstdlib>
#include "esp_ota_ops.h"
//#include "esp_https_ota.h"
#include "esp_http_client.h"
#include "esp_system.h"
#include "esp_partition.h"

#include "print_uart/print_uart.h"
#include "./ota_update.h"
#include "./custom/ota_update_define.h"
#include "config_var/config_var.h"
#include "leds/leds.h"
#include "./custom/config.h"


static const char* LOG_TAG __attribute__((unused)) = "NETWORK";


uint16_t OtaUpdate::_checkUrlExists(const std::string& firmwareURL)
{
    esp_http_client_config_t config = {};
    config.url = firmwareURL.c_str();
    config.method = HTTP_METHOD_HEAD;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    esp_err_t err = esp_http_client_perform(client);
    if (err != ESP_OK)
    {
        printUartI(LOG_TAG, "OtaUpdate esp_http_client_perform ERROR");
        return 500;
    }

    uint16_t status = esp_http_client_get_status_code(client);
    esp_http_client_cleanup(client);

    printUartI(LOG_TAG, "OtaUpdate status=%d", status);
    if (status == 200)
    {
        return 200;
    }
    return status;
}


const std::string OtaUpdate::_getVersion(const std::string& firmwareURL)
{
    char version_buffer[200];
    esp_http_client_config_t config = {};
    config.url = firmwareURL.c_str();
    config.method = HTTP_METHOD_GET;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL)
	{
        printUartW(LOG_TAG, "esp_http_client_init() falló");
        return std::string("esp_http_client_init() falló");
    }

    esp_err_t err = esp_http_client_open(client, 0);
    printUartI(LOG_TAG, "firmwareURL=%s", firmwareURL.c_str());

    std::string result;
    if (err == ESP_OK)
    {
        int content_length = esp_http_client_fetch_headers(client);
        printUartI(LOG_TAG, "Content-Length: %d", content_length);

        const size_t buf_size = sizeof(version_buffer);
        size_t total_read = 0;
        int read_len = 0;
        while ((read_len = esp_http_client_read(client, version_buffer + total_read, buf_size - 1 - total_read)) > 0)
        {
            total_read += read_len;
            if (total_read >= buf_size - 1) break;
        }

        version_buffer[total_read] = '\0';
        result.assign(version_buffer, total_read);
    }
    else
    {
        printUartW(LOG_TAG, "esp_http_client_open() falló: %s", esp_err_to_name(err));
    }

    esp_http_client_cleanup(client);
    return result;
}


void OtaUpdate::_update(const std::string& firmwareURL)
{
    printUartI(LOG_TAG, "Iniciando descarga OTA manual desde: %s", firmwareURL.c_str());
    

    esp_http_client_config_t config = {};
    config.url = firmwareURL.c_str();
    config.method = HTTP_METHOD_GET;
    config.timeout_ms = 10000;
    config.transport_type = HTTP_TRANSPORT_OVER_TCP;
    config.cert_pem = NULL;

    esp_http_client_handle_t client = esp_http_client_init(&config);
    if (client == NULL)
    {
        printUartE(LOG_TAG, "Fallo al inicializar cliente HTTP");
        return;
    }

    esp_err_t err = esp_http_client_open(client, 0);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "Fallo al abrir conexión HTTP: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return;
    }

    int content_length = esp_http_client_fetch_headers(client);
    if (content_length <= 0)
    {
        printUartE(LOG_TAG, "Longitud de contenido inválida: %d", content_length);
        esp_http_client_cleanup(client);
        return;
    }

    const esp_partition_t* update_partition = esp_ota_get_next_update_partition(NULL);
    if (update_partition == NULL)
    {
        printUartE(LOG_TAG, "No se encontró partición OTA disponible");
        esp_http_client_cleanup(client);
        return;
    }

    printUartI(LOG_TAG, "Escribiendo en partición: %s", update_partition->label);

    esp_ota_handle_t ota_handle;
    err = esp_ota_begin(update_partition, OTA_SIZE_UNKNOWN, &ota_handle);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "Fallo en esp_ota_begin: %s", esp_err_to_name(err));
        esp_http_client_cleanup(client);
        return;
    }

    uint16_t* buffer = (uint16_t*)malloc(OTA_UPDATE_BUFFER_SIZE);
    if (buffer == NULL)
    {
        printUartE(LOG_TAG, "Fallo al reservar buffer");
        esp_ota_abort(ota_handle);
        esp_http_client_cleanup(client);
        return;
    }

    int bytes_read = 0;
    int total_written = 0;
    bool ledBlink = false;
    int lastPercentage = -1;

    while ((bytes_read = esp_http_client_read(client, (char*)buffer, OTA_UPDATE_BUFFER_SIZE)) > 0)
    {
        err = esp_ota_write(ota_handle, buffer, bytes_read);
        if (err != ESP_OK)
        {
            printUartE(LOG_TAG, "Fallo al escribir OTA: %s", esp_err_to_name(err));
            free(buffer);
            esp_ota_abort(ota_handle);
            esp_http_client_cleanup(client);
            return;
        }

        total_written += bytes_read;
        int progressPercentage = (total_written * 100) / content_length;

        if (progressPercentage != lastPercentage)
        {
            lastPercentage = progressPercentage;
            ledBlink = !ledBlink;
            otaUpdateLedsDownloading(ledBlink);
            printUartI(LOG_TAG, "Descargando %d%%", progressPercentage);
        }

        vTaskDelay(pdMS_TO_TICKS(10));
    }

    free(buffer);
    esp_http_client_cleanup(client);

    err = esp_ota_end(ota_handle);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "Fallo en esp_ota_end: %s", esp_err_to_name(err));
        return;
    }

    err = esp_ota_set_boot_partition(update_partition);
    if (err != ESP_OK)
    {
        printUartE(LOG_TAG, "Fallo al establecer partición de arranque: %s", esp_err_to_name(err));
        return;
    }

    printUartI(LOG_TAG, "Actualización OTA completada. Reiniciando...");
    esp_restart();
}


void OtaUpdate::update()
{
    printUartI(LOG_TAG, "Llamada a 'update()'", true);
    _update(getUrl());
}


const std::string OtaUpdate::_getServerUrl()
{
    std::string url = ConfigVar::getValueByName("CFG_OTA_URL");
    return url.empty() ? std::string(OTA_SERVER_URL_DEFAULT) : url;
}


const std::string OtaUpdate::getUrl()
{
    return _getServerUrl() + "/" + OTA_SERVER_PATH + "/" + OTA_FILENAME;
}


uint16_t OtaUpdate::checkUrl()
{
    return _checkUrlExists(getUrl());
}


const std::string OtaUpdate::getVersionUrl()
{
    return _getServerUrl() + "/" + OTA_SERVER_PATH + "/" + OTA_FILE_VERSION;
}


uint16_t OtaUpdate::checkUrlVersion()
{
    return _checkUrlExists(getVersionUrl());
}


const std::string OtaUpdate::getVersion()
{
    printUartI(LOG_TAG, "Llamada a 'getVersion()'", true);
    return _getVersion(getVersionUrl());
}

#endif
