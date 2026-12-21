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
#pragma once

#include <cstdint>
#include <string>
#include <vector>
#include <mutex>

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"


/**
 * Niveles de log
 */
#define LEVEL_ERROR   1
#define LEVEL_WARNING 2
#define LEVEL_INFO    3
#define LEVEL_DEBUG   4


class UartLogger
{
    private:
        bool _uart_ready;
        SemaphoreHandle_t _uartMutex;

        void _uartWriteChunks(const char* msg);
        std::string _coloredLine(const char* rawLine);
        void _printLine(const char* rawLine);
        const char* _levelToString(uint8_t level);
        bool _levelEnabled(uint8_t level, const char* LOG_TAG);

    public:
        UartLogger();

        /**
        * Logger con nivel, timestamp y chunks.
        * @param level     Nivel de log (ERROR, WARNING, INFO, DEBUG)
        * @param LOG_TAG   Etiqueta del módulo (ej. "RELAYS")
        * @param format    Cadena estilo printf
        * @param ...       Argumentos variables
        */

        void setupUart();
        void printUartLevel(uint8_t level, const char* LOG_TAG, const char* format, ...);
        void uartPrintf(const char* format, ...);
};

// ================== NUEVO: BUFFER DE LOGS ==================
class LogBuffer
{
    public:
        static constexpr size_t MAX_LINES = 100;
        void push(const std::string& line);
        std::vector<std::string> get() const;
        void clear();
    private:
        mutable std::mutex mtx;
        std::vector<std::string> buffer;
};

// Variables globales
extern LogBuffer g_logBuffer;
extern bool g_logToBufferEnabled;


// ================== FIN NUEVO ==================

// 👇 Declaración de la instancia global
extern UartLogger g_uartLogger;

// 👇 Macros que usan esa instancia global
#define printUartE(LOG_TAG, ...) g_uartLogger.printUartLevel(LEVEL_ERROR, LOG_TAG, __VA_ARGS__)
#define printUartW(LOG_TAG, ...) g_uartLogger.printUartLevel(LEVEL_WARNING, LOG_TAG, __VA_ARGS__)
#define printUartI(LOG_TAG, ...) g_uartLogger.printUartLevel(LEVEL_INFO, LOG_TAG, __VA_ARGS__)
#define printUartD(LOG_TAG, ...) g_uartLogger.printUartLevel(LEVEL_DEBUG, LOG_TAG, __VA_ARGS__)
#define printUart(...)           g_uartLogger.uartPrintf(__VA_ARGS__)