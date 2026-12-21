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

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "freertos/FreeRTOS.h"
#include "freertos/semphr.h"
#include <string>

#include "./custom/config.h"


class HttpClientOperation
{

    private:

        HttpClientOperation();
        ~HttpClientOperation();
        HttpClientOperation(const HttpClientOperation&) = delete;
        HttpClientOperation& operator=(const HttpClientOperation&) = delete;

        // Estado compartido
        static SemaphoreHandle_t httpClientSemaphore;
        static portMUX_TYPE httpSemMux;
        static uint32_t activeKey;
        static char http_client_buffer_send[HTTP_CLIENT_MAX_SEND];
        // Respuesta HTTP separada del buffer de URL (blindaje: evita que la
        // respuesta corrompa la URL/parámetros mientras se construye el envío).
        // Solo ocupa heap mientras dura la operación (se libera en end()).
        std::string response_body;
        int16_t _status = -1;

        void init();
        bool initialized = false;


        // Init perezosa del semáforo
        static void initSemaphore();

        // Valida la clave activa
        bool checkKey(uint32_t key) const;

    public:
        // Instancia única (singleton)
        static HttpClientOperation& getInstance();

        // Genera clave única (ticks del sistema)
        uint32_t getTimerNumeric() const;

        // Inicio: toma semáforo, fija clave y limpia buffer
        bool start(uint32_t key);

        // Setter del buffer (std::string)
        bool set(uint32_t key, const std::string& s);
        // Setter del buffer (C-string)
        bool set(uint32_t key, const char* s);

        // Append del buffer (C-string)
        bool append(uint32_t key, const char* s);
        // Append del buffer (std::string)
        bool append(uint32_t key, const std::string& s);

        // Append con formato estilo printf
        bool appendf(uint32_t key, const char* fmt, ...);

        // get status
        int16_t getStatus(uint32_t key) const;

        // get status OK
        bool getStatusOk(uint32_t key) const;

        // Lectura del buffer (const)
        const char* getBuffer(uint32_t key) const;

        // Envío HTTP GET usando el buffer como URL
        bool send(uint32_t key);

        // Fin: libera semáforo (solo si la clave coincide)
        void end(uint32_t key);

};

#endif // CONFIG_COMPILE_WITH_NETWORK



