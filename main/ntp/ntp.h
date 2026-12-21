/**
 * @file        ntp.h
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @license     MIT License
 *
 * @details
 * Sincronización de hora por NTP/SNTP con reintentos limitados. El arranque se
 * dispara al conectarse el WiFi y al guardar la configuración de red. Se
 * configura desde la página "Configuración Red":
 *   - CFG_NTP_ENABLE   : activa/desactiva la sincronización
 *   - CFG_NTP_SERVER   : servidor NTP (p. ej. pool.ntp.org)
 *   - CFG_NTP_TZ_PRESET: zona horaria (todas las zonas del mundo, 0..108)
 */
#include "CONFIG.h"
#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <string>
#include <cstdint>


class NtpClass
{
    public:

        // Reintentos limitados para no bloquear el sistema (sensores/bombas/
        // webserver/exportación). Si en NTP_MAX_ATTEMPTS ventanas no se logra
        // sincronizar, el servicio se detiene hasta la próxima reconexión/config.
        static constexpr uint8_t  NTP_MAX_ATTEMPTS         = 5;     // nº máximo de intentos
        static constexpr uint32_t NTP_ATTEMPT_INTERVAL_MS  = 60000; // ventana por intento (60 s)
        static constexpr uint32_t NTP_CHECK_INTERVAL_MS    = 5000;  // frecuencia de comprobación

        // Configura y arranca el servicio SNTP con los valores actuales de
        // configuración. Es idempotente: se puede llamar en cada reconexión
        // o después de guardar la configuración de red.
        void init();

        // true si el servicio SNTP está arrancado (independiente de la sincronización).
        bool isRunning();

        // true si la hora del sistema ya se ha sincronizado con un servidor NTP.
        bool isSynchronized();

        // true si NTP está habilitado por configuración Y tiene servidor definido
        // (CFG_NTP_ENABLE=1 y CFG_NTP_SERVER no vacío). Un servidor vacío equivale
        // a tener NTP desactivado.
        bool isEnabled();

        // Hora local formateada "YYYY-MM-DD HH:MM:SS". Devuelve cadena vacía
        // si el reloj no está sincronizado todavía.
        std::string getLocalTimeString();

        // Hora local actual (0-23) para las reglas de relés (variable reloj_hora).
        // Devuelve -1 si la hora aún no se ha sincronizado por NTP.
        int getLocalHour();

        // Zona horaria POSIX configurada (para mostrarla en el web).
        std::string getTimezone();

        // Vuelca en el puerto serie el estado detallado de SNTP (diagnóstico):
        // servicio activo, servidor resuelto, reachability y hora actual.
        void printDebugStatus();

        // Crea la tarea "ntp_init" que ejecuta syncLoop() (con 1 s de espera).
        // Se llama al conectar WiFi y al guardar la configuración de red.
        void startSyncTask();

        // Bucle de sincronización con reintentos limitados (se ejecuta en la tarea
        // ntp_init): hasta NTP_MAX_ATTEMPTS intentos, cada uno esperando hasta
        // NTP_ATTEMPT_INTERVAL_MS. Si no sincroniza, detiene el servicio.
        void syncLoop();

        // Detiene el servicio SNTP si estaba activo.
        void stop();

    private:

        bool _running = false;
        // lwIP SNTP guarda el PUNTERO del nombre (no copia la cadena). Este
        // miembro mantiene viva la cadena del servidor mientras el servicio
        // SNTP esté en marcha (evita punteros colgantes que rompen el DNS).
        std::string _server;
};

extern NtpClass Ntp;

#endif // CONFIG_COMPILE_WITH_NETWORK == 1
