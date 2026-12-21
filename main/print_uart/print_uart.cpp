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

 
#include "driver/uart.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include <cstdarg>
#include <cstring>
#include <string>
#include <stdio.h>

#include "./print_uart.h"
#include "./custom/levels.h"
#include "esp_log.h"
#include "config_var/config_var.h"

// Declaración de instancia global
UartLogger g_uartLogger;

// ================== NUEVO: BUFFER DE LOGS ==================
LogBuffer g_logBuffer;
bool g_logToBufferEnabled = false;

void LogBuffer::push(const std::string& line)
{
    std::lock_guard<std::mutex> lock(mtx);
    if (buffer.size() >= MAX_LINES)
	{
        buffer.erase(buffer.begin());
    }
    buffer.push_back(line);
}

std::vector<std::string> LogBuffer::get() const 
{
    std::lock_guard<std::mutex> lock(mtx);
    return buffer;
}

void LogBuffer::clear()
{
    std::lock_guard<std::mutex> lock(mtx);
    buffer.clear();
}
// ================== FIN NUEVO ==================


#define ANSI_COLOR_WHITE   "\x1b[37m"
#define ANSI_COLOR_RED     "\x1b[31m"
#define ANSI_COLOR_GREEN   "\x1b[32m"
#define ANSI_COLOR_YELLOW  "\x1b[38;5;178m"
#define ANSI_COLOR_MAGENTA "\x1b[35m"
#define ANSI_COLOR_RESET   "\x1b[0m"

// Evita bloqueos indefinidos si alguna tarea deja retenido el mutex del logger.
#define UART_LOG_MUTEX_WAIT_MS 250


UartLogger::UartLogger(): _uart_ready(false), _uartMutex(NULL)
{
    // Crear el mutex después de tener el driver/entorno listo
    _uartMutex = xSemaphoreCreateMutex();
}


void UartLogger::setupUart()
{
    const uint8_t txPin = GPIO_NUM_1;
    const uint8_t rxPin = GPIO_NUM_3;

    uart_config_t uart_config = {};
    uart_config.baud_rate = 115200;
    uart_config.data_bits = UART_DATA_8_BITS;
    uart_config.parity    = UART_PARITY_DISABLE;
    uart_config.stop_bits = UART_STOP_BITS_1;
    uart_config.flow_ctrl = UART_HW_FLOWCTRL_DISABLE;
    uart_param_config(UART_NUM_0, &uart_config);
    uart_set_pin(UART_NUM_0, txPin, rxPin, UART_PIN_NO_CHANGE, UART_PIN_NO_CHANGE);

    esp_err_t err = uart_driver_install(UART_NUM_0, 8192, 0, 0, NULL, 0);
    _uart_ready = (err == ESP_OK);
}


void UartLogger::_uartWriteChunks(const char* msg)
{
    if (!_uart_ready || !msg) return;

    size_t len = strlen(msg);
    const size_t chunkSize = 50;

    for (size_t i = 0; i < len; i += chunkSize)
    {
        size_t thisChunk = (len - i < chunkSize) ? (len - i) : chunkSize;
        uart_write_bytes(UART_NUM_0, msg + i, thisChunk);
    }
    uart_write_bytes(UART_NUM_0, "\n\r", 2);
}


std::string UartLogger::_coloredLine(const char* rawLine)
{
    const char* colorStart = "";
    const char* colorEnd   = ANSI_COLOR_RESET;
    const char* line       = rawLine;

    if (strncmp(line, "EEE ", 4) == 0 || strncmp(line, "_EEE ", 5) == 0)
    {
        colorStart = ANSI_COLOR_RED;
    }
    else if (strncmp(line, "WWW ", 4) == 0 || strncmp(line, "_WWW ", 5) == 0)
    {
        colorStart = ANSI_COLOR_YELLOW;
    }
    else if (strncmp(line, "DDD ", 4) == 0 || strncmp(line, "_DDD ", 5) == 0)
    {
        colorStart = ANSI_COLOR_GREEN;
    }
    else if (strncmp(line, "III ", 4) == 0 || strncmp(line, "_III ", 5) == 0)
    {
        colorStart = ANSI_COLOR_WHITE;
    }
    else if (strncmp(line, "CCC ", 4) == 0)
    {
        colorStart = ANSI_COLOR_MAGENTA;
    }

    if (line[0] == '_' && line[4] == ' ')
        line += 5;

    std::string result;
    result.reserve(strlen(line) + 20);
    result.append(colorStart);
    result.append(line);
    result.append(colorEnd);
    return result;
}


void UartLogger::_printLine(const char* rawLine)
{
    if (!_uart_ready) return;

    // ===== NUEVO: Guardar en buffer si está habilitado =====
    if (g_logToBufferEnabled && rawLine)
	{
        g_logBuffer.push(std::string(rawLine));
    }

    std::string colored = _coloredLine(rawLine);
    _uartWriteChunks(colored.c_str());
}


const char* UartLogger::_levelToString(uint8_t level)
{
    switch (level)
    {
        case LEVEL_ERROR:   return "EEE";
        case LEVEL_WARNING: return "WWW";
        case LEVEL_INFO:    return "III";
        case LEVEL_DEBUG:   return "DDD";
        default:            return "???";
    }
}


bool UartLogger::_levelEnabled(uint8_t level, const char* LOG_TAG)
{
    int8_t moduleLevel = getModuleLogLevel(LOG_TAG);

    if (moduleLevel < 0)
    {
        // No usar uartPrintf aquí para evitar recursión/deadlock
        char buf[64];
        snprintf(buf, sizeof(buf), "[ERR] '%s' NOT IN LEVEL-TEST", LOG_TAG);
        _printLine(buf);
        return false;
    }
    if (moduleLevel == 0) return false;
    return level <= moduleLevel;
}


void UartLogger::uartPrintf(const char* format, ...)
{
    if (!_uart_ready) return;
    if (_uartMutex == NULL) return;

    if (xSemaphoreTake(_uartMutex, pdMS_TO_TICKS(UART_LOG_MUTEX_WAIT_MS)) == pdTRUE)
    {
        va_list args;
        va_start(args, format);
        char* buf = nullptr;
        int len = vasprintf(&buf, format, args);
        va_end(args);

        if (len < 0 || !buf)
        {
            xSemaphoreGive(_uartMutex);
            return;
        }

        _printLine(buf);
        free(buf);

        xSemaphoreGive(_uartMutex);
    }
}


void UartLogger::printUartLevel(uint8_t level, const char* LOG_TAG, const char* format, ...)
{
    if (!_uart_ready) return;
    if (!_levelEnabled(level, LOG_TAG)) return;
    if (_uartMutex == NULL) return;

    if (xSemaphoreTake(_uartMutex, pdMS_TO_TICKS(UART_LOG_MUTEX_WAIT_MS)) != pdTRUE)
    {
        return;
    }

    va_list args;
    va_start(args, format);
    char* msg = nullptr;
    int len = vasprintf(&msg, format, args);
    va_end(args);

    if (len < 0 || !msg)
    {
        xSemaphoreGive(_uartMutex);
        return;
    }

    const char* levelStr = _levelToString(level);
    uint32_t timestamp = esp_log_timestamp();

    char* final = nullptr;
    int len2 = asprintf(&final, "%s (%lu) %s: %s", levelStr, (unsigned long)timestamp, LOG_TAG, msg);
    free(msg);

    if (len2 < 0 || !final)
    {
        xSemaphoreGive(_uartMutex);
        return;
    }

    _printLine(final);
    free(final);

    xSemaphoreGive(_uartMutex);
}