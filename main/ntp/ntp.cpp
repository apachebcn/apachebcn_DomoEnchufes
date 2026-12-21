/**
 * @file        ntp.cpp
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @license     MIT License
 *
 * @details
 * Implementación de la sincronización de hora por SNTP usando la API de
 * ESP-IDF (esp_sntp / lwIP). La zona horaria se aplica en formato POSIX.
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "ntp.h"

#include <cstdlib>
#include <ctime>

#include "esp_sntp.h"
#include "esp_system.h"
#include "esp_timer.h"
#include "lwip/ip_addr.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "config_var/config_var.h"
#include "print_uart/print_uart.h"


// Tag registrado en print_uart/custom/levels.h (controla CFG_LOG_LEVEL_NETWORK).
static const char* LOG_TAG __attribute__((unused)) = "NETWORK";

NtpClass Ntp;

// Flag persistente "hora válida": se pone a true la primera vez que SNTP
// sincroniza y se mantiene hasta el reinicio. Las reglas de relés (variable
// reloj_hora) lo usan para saber si la hora puede compararse. No se usa
// sntp_get_sync_status() porque se resetea tras cada sync.
static bool s_synced = false;

// Generación del bucle de sincronización: al incrementarse (nueva reconexión o
// nuevo startSyncTask) los bucles antiguos se cancelan para no interferir.
static uint32_t s_sync_generation = 0;


// ---------------------------------------------------------------------------
// Zonas horarias de todo el mundo. Cada entrada asocia el valor de
// CFG_NTP_TZ_PRESET con su etiqueta (se muestra en la página de red) y su
// cadena POSIX (para setenv("TZ")). El mismo listado con los mismos índices se
// mantiene en vps_files/assets/js/config_network.js (NTP_TZ_PRESETS).
//
// En POSIX el offset de la cadena es el que hay que SUMAR a la hora local para
// obtener UTC, es decir, con el signo invertido respecto al desplazamiento UTC
// habitual (UTC+5 local -> cadena "UTC-5").
// ---------------------------------------------------------------------------
struct TzEntry
{
    int         preset;
    const char* label;
    const char* posix;
};

static const TzEntry kTimezoneTable[] =
{
    // -------------------------- Europa --------------------------
    {  0, "España (Madrid) / Europa Central",          "CET-1CEST,M3.5.0,M10.5.0/3" },
    {  1, "Reino Unido / Irlanda",                      "GMT0BST,M3.5.0/1,M10.5.0" },
    {  2, "Portugal (Lisboa)",                          "WET0WEST,M3.5.0/1,M10.5.0" },
    {  3, "Islas Canarias (España)",                    "WET0WEST,M3.5.0/1,M10.5.0" },
    {  4, "Europa del Este (Atenas, Helsinki)",         "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    {  5, "Ucrania (Kiev)",                             "EET-2EEST,M3.5.0/3,M10.5.0/4" },
    {  6, "Turquía (Estambul)",                         "TRT-3" },
    {  7, "Bielorrusia (Minsk)",                        "MSK-3" },
    {  8, "Rusia - Moscú",                              "MSK-3" },
    {  9, "Rusia - Kaliningrado",                       "EET-2" },
    { 10, "Rusia - Samara",                             "SAMT-4" },
    { 11, "Rusia - Ekaterimburgo",                      "YEKT-5" },
    { 12, "Rusia - Omsk",                               "OMST-6" },
    { 13, "Rusia - Krasnoyarsk",                        "KRAT-7" },
    { 14, "Rusia - Irkutsk",                            "IRKT-8" },
    { 15, "Rusia - Yakutsk",                            "YAKT-9" },
    { 16, "Rusia - Vladivostok",                        "VLAT-10" },
    { 17, "Rusia - Magadán",                            "MAGT-11" },
    { 18, "Rusia - Kamchatka",                          "PETT-12" },
    // ---------------------- América del Norte ------------------
    { 19, "EE.UU./Canadá Este (Nueva York, Toronto)",   "EST5EDT,M3.2.0,M11.1.0" },
    { 20, "EE.UU./Canadá Central (Chicago, Winnipeg)",  "CST6CDT,M3.2.0,M11.1.0" },
    { 21, "EE.UU./Canadá Montaña (Denver, Edmonton)",   "MST7MDT,M3.2.0,M11.1.0" },
    { 22, "EE.UU./Canadá Pacífico (L.A., Vancouver)",   "PST8PDT,M3.2.0,M11.1.0" },
    { 23, "Alaska (Anchorage)",                         "AKST9AKDT,M3.2.0,M11.1.0" },
    { 24, "Hawái (Honolulu)",                           "HST10" },
    { 25, "Arizona (Phoenix, sin DST)",                 "MST7" },
    { 26, "Terranova (San Juan de Terranova)",          "NST3:30NDT,M3.2.0,M11.1.0" },
    { 27, "México (Ciudad de México, sin DST)",         "CST6" },
    // -------------------- Centroamérica y Caribe ---------------
    { 28, "Guatemala / Honduras / El Salvador",         "CST6" },
    { 29, "Panamá / Costa Rica",                        "EST5" },
    { 30, "Cuba (La Habana)",                           "CST5CDT,M3.2.0,M11.1.0" },
    { 31, "Jamaica",                                    "EST5" },
    { 32, "Puerto Rico",                                "AST4" },
    { 33, "Rep. Dominicana",                            "AST4" },
    // -------------------------- Sudamérica ---------------------
    { 34, "Colombia (Bogotá)",                          "COT5" },
    { 35, "Perú (Lima)",                                "PET5" },
    { 36, "Venezuela (Caracas)",                        "VET4" },
    { 37, "Ecuador (Quito)",                            "ECT5" },
    { 38, "Bolivia (La Paz)",                           "BOT4" },
    { 39, "Paraguay (Asunción, sin DST)",               "PYT4" },
    { 40, "Chile (Santiago)",                           "CLT4CLST,M9.1.6/24,M4.1.6/24" },
    { 41, "Argentina (Buenos Aires)",                   "ART3" },
    { 42, "Uruguay (Montevideo)",                       "UYT3" },
    { 43, "Brasil Este (São Paulo, Río)",               "BRT3" },
    { 44, "Brasil Oeste (Manaus)",                      "AMT4" },
    // --------------------------- África -------------------------
    { 45, "Marruecos (Casablanca, UTC+1)",              "WET-1" },
    { 46, "Argelia / Túnez",                            "CET-1" },
    { 47, "Egipto (El Cairo)",                          "EET-2" },
    { 48, "Sudáfrica (Johannesburgo)",                  "SAST-2" },
    { 49, "Nigeria (Lagos)",                            "WAT-1" },
    { 50, "Kenia (Nairobi)",                            "EAT-3" },
    // ---------------------------- Asia --------------------------
    { 51, "Israel (Jerusalén)",                         "IST-2IDT,M3.4.4/26,M10.5.0" },
    { 52, "Arabia Saudí (Riad)",                        "AST-3" },
    { 53, "Emiratos Árabes (Dubái)",                    "GST-4" },
    { 54, "Irán (Teherán)",                             "IRST-3:30" },
    { 55, "Afganistán (Kabul)",                         "AFT-4:30" },
    { 56, "Pakistán (Karachi)",                         "PKT-5" },
    { 57, "India (Nueva Delhi)",                        "IST-5:30" },
    { 58, "Sri Lanka",                                  "IST-5:30" },
    { 59, "Nepal (Katmandú)",                           "NPT-5:45" },
    { 60, "Bangladés (Daca)",                           "BST-6" },
    { 61, "Kazajistán (Almatý)",                        "ALMT-6" },
    { 62, "Uzbekistán (Taskent)",                       "UZT-5" },
    { 63, "China (Pekín)",                              "CST-8" },
    { 64, "Mongolia (Ulán Bator)",                      "ULAT-8" },
    { 65, "Taiwán (Taipéi)",                            "CST-8" },
    { 66, "Hong Kong",                                  "HKT-8" },
    { 67, "Japón (Tokio)",                              "JST-9" },
    { 68, "Corea (Seúl)",                               "KST-9" },
    { 69, "Tailandia (Bangkok)",                        "ICT-7" },
    { 70, "Vietnam (Hanói)",                            "ICT-7" },
    { 71, "Indonesia (Yakarta)",                        "WIB-7" },
    { 72, "Indonesia (Bali)",                           "WITA-8" },
    { 73, "Malasia / Singapur",                         "MYT-8" },
    { 74, "Filipinas (Manila)",                         "PHT-8" },
    { 75, "Myanmar (Rangún)",                           "MMT-6:30" },
    // --------------------------- Oceanía ------------------------
    { 76, "Australia Este (Sídney)",                    "AEST-10AEDT,M10.1.0,M4.1.0/3" },
    { 77, "Australia Central (Adelaida)",               "ACST-9:30ACDT,M10.1.0,M4.1.0/3" },
    { 78, "Australia Oeste (Perth)",                    "AWST-8" },
    { 79, "Nueva Zelanda (Auckland)",                   "NZST-12NZDT,M9.5.0,M4.1.0/3" },
    { 80, "Papúa Nueva Guinea",                         "PGT-10" },
    { 81, "Fiyi",                                       "FJT-12" },
    // ------------------------ UTC genéricos ---------------------
    {  82, "UTC+0:00",  "UTC+0"  },
    {  83, "UTC+1:00",  "UTC-1"  },
    {  84, "UTC+2:00",  "UTC-2"  },
    {  85, "UTC+3:00",  "UTC-3"  },
    {  86, "UTC+4:00",  "UTC-4"  },
    {  87, "UTC+5:00",  "UTC-5"  },
    {  88, "UTC+6:00",  "UTC-6"  },
    {  89, "UTC+7:00",  "UTC-7"  },
    {  90, "UTC+8:00",  "UTC-8"  },
    {  91, "UTC+9:00",  "UTC-9"  },
    {  92, "UTC+10:00", "UTC-10" },
    {  93, "UTC+11:00", "UTC-11" },
    {  94, "UTC+12:00", "UTC-12" },
    {  95, "UTC+13:00", "UTC-13" },
    {  96, "UTC+14:00", "UTC-14" },
    {  97, "UTC-1:00",  "UTC+1"  },
    {  98, "UTC-2:00",  "UTC+2"  },
    {  99, "UTC-3:00",  "UTC+3"  },
    { 100, "UTC-4:00",  "UTC+4"  },
    { 101, "UTC-5:00",  "UTC+5"  },
    { 102, "UTC-6:00",  "UTC+6"  },
    { 103, "UTC-7:00",  "UTC+7"  },
    { 104, "UTC-8:00",  "UTC+8"  },
    { 105, "UTC-9:00",  "UTC+9"  },
    { 106, "UTC-10:00", "UTC+10" },
    { 107, "UTC-11:00", "UTC+11" },
    { 108, "UTC-12:00", "UTC+12" },
};

static const TzEntry* findTimezone(int preset)
{
    for (const TzEntry& e : kTimezoneTable)
    {
        if (e.preset == preset) return &e;
    }
    return nullptr;
}

// Construye la cadena de zona horaria POSIX a partir del preset elegido.
static std::string buildPosixTz()
{
    const TzEntry* e = findTimezone(ConfigVar::getValueIntByName("CFG_NTP_TZ_PRESET"));
    return e ? std::string(e->posix) : std::string("UTC+0");
}

// Etiqueta legible de la zona horaria configurada (para mostrar en el web).
static std::string getTimezoneLabel()
{
    const TzEntry* e = findTimezone(ConfigVar::getValueIntByName("CFG_NTP_TZ_PRESET"));
    return e ? std::string(e->label) : std::string("UTC+0:00");
}


// Aviso en puerto serie al completarse la primera sincronización de hora.
static void ntpSyncNotification(struct timeval* tv)
{
    (void)tv;
    s_synced = true;
    printUartI(LOG_TAG, "🕐 NTP Hora sincronizada: %s", Ntp.getLocalTimeString().c_str());
}


void NtpClass::init()
{
    // NTP desactivado (CFG_NTP_ENABLE=0) o sin servidor -> como si estuviera off
    if (!isEnabled())
    {
        if (_running)
        {
            stop();
            printUartI(LOG_TAG, "🕐 NTP: desactivado por configuración (off o sin servidor)");
        }
        return;
    }

    std::string server = ConfigVar::getValueByName("CFG_NTP_SERVER");
    if (server.empty())
    {
        server = "pool.ntp.org";
    }

    // Aplicar la zona horaria POSIX generada desde la configuración simplificada
    const std::string tz = buildPosixTz();
    setenv("TZ", tz.c_str(), 1);
    tzset();

    // Reconfiguración limpia: si ya estaba en marcha se detiene y se vuelve a arrancar
    if (_running)
    {
        stop();
    }

    esp_sntp_setoperatingmode(SNTP_OPMODE_POLL);
    esp_sntp_set_time_sync_notification_cb(ntpSyncNotification);
    // IMPORTANTE: lwIP SNTP guarda el PUNTERO del nombre, no copia la cadena.
    // Hay que mantenerla viva en _server (miembro persistente) o el puntero
    // quedaría colgante al salir de init() y el DNS del SNTP fallaría.
    _server = server;
    esp_sntp_setservername(0, _server.c_str());
    esp_sntp_init();
    _running = true;

    printUartI(LOG_TAG, "🕐 NTP: configurado, servidor '%s', TZ '%s' (%s)",
               server.c_str(), tz.c_str(), getTimezoneLabel().c_str());
}

void NtpClass::stop()
{
    if (_running)
    {
        esp_sntp_stop();
        _running = false;
    }
}


void NtpClass::startSyncTask()
{
    xTaskCreate([](void*)
    {
        vTaskDelay(pdMS_TO_TICKS(1000)); // espera a que la red esté estable
        Ntp.syncLoop();
        vTaskDelete(NULL);
    }, "ntp_init", 4096, NULL, 5, NULL);
}


void NtpClass::syncLoop()
{
    // No hacer ningún intento si NTP está desactivado o sin servidor.
    if (!isEnabled())
    {
        printUartI(LOG_TAG, "🕐 NTP: desactivado (off o sin servidor). No se sincroniza.");
        return;
    }

    // Nueva generación: cancela cualquier bucle anterior (p. ej. tras reconexión).
    const uint32_t myGen = ++s_sync_generation;

    for (uint8_t attempt = 1; attempt <= NTP_MAX_ATTEMPTS; attempt++)
    {
        if (myGen != s_sync_generation || !isEnabled())
        {
            return;  // superado por una reconexión o desactivado a mitad de camino
        }

        init();  // arrancar (o rearmar) SNTP para este intento

        printUartI(LOG_TAG, "🕐 NTP: intento %u/%u (servidor '%s')",
                   attempt, NTP_MAX_ATTEMPTS, _server.c_str());

        // Ventana del intento: comprobar sync cada NTP_CHECK_INTERVAL_MS
        for (uint32_t waited = 0; waited < NTP_ATTEMPT_INTERVAL_MS; waited += NTP_CHECK_INTERVAL_MS)
        {
            vTaskDelay(pdMS_TO_TICKS(NTP_CHECK_INTERVAL_MS));
            if (myGen != s_sync_generation) return;      // nueva reconexión → abortar
            if (isSynchronized())
            {
                printUartI(LOG_TAG, "🕐 NTP: sincronizado en el intento %u/%u. Hora: %s",
                           attempt, NTP_MAX_ATTEMPTS, getLocalTimeString().c_str());
                return;
            }
        }

        if (attempt < NTP_MAX_ATTEMPTS)
        {
            if (myGen != s_sync_generation) return;
            printUartI(LOG_TAG, "🕐 NTP: intento %u/%u sin respuesta. Próximo intento en %us.",
                       attempt, NTP_MAX_ATTEMPTS, NTP_ATTEMPT_INTERVAL_MS / 1000);
        }
    }

    printUartI(LOG_TAG, "🕐 NTP: no sincronizado tras %u intentos (cada %us). Se detiene hasta próxima reconexión/config.",
               NTP_MAX_ATTEMPTS, NTP_ATTEMPT_INTERVAL_MS / 1000);
    stop();
}

bool NtpClass::isRunning()
{
    return _running && esp_sntp_enabled();
}


bool NtpClass::isSynchronized()
{
    // Una vez sincronizado se mantiene "hora válida" hasta el reinicio.
    return _running && s_synced;
}


bool NtpClass::isEnabled()
{
    // NTP activo solo si CFG_NTP_ENABLE=1 y CFG_NTP_SERVER no está vacío.
    return ConfigVar::getValueBoolByName("CFG_NTP_ENABLE") &&
           !ConfigVar::getValueByName("CFG_NTP_SERVER").empty();
}


std::string NtpClass::getLocalTimeString()
{
    time_t now = time(nullptr);
    struct tm timeinfo;

    if (now == static_cast<time_t>(-1) || !localtime_r(&now, &timeinfo))
    {
        return "";
    }

    // El reloj del sistema arranca en 1970; si el año es anterior a 2016
    // significa que todavía no hay una hora válida sincronizada.
    if (timeinfo.tm_year < (2016 - 1900))
    {
        return "";
    }

    char buffer[64];
    strftime(buffer, sizeof(buffer), "%Y-%m-%d %H:%M:%S", &timeinfo);
    return std::string(buffer);
}


int NtpClass::getLocalHour()
{
    if (!s_synced)
    {
        return -1;
    }

    time_t now = time(nullptr);
    struct tm timeinfo;
    if (now == static_cast<time_t>(-1) || !localtime_r(&now, &timeinfo))
    {
        return -1;
    }

    return timeinfo.tm_hour;
}


std::string NtpClass::getTimezone()
{
    return getTimezoneLabel();
}


void NtpClass::printDebugStatus()
{
    printUartI(LOG_TAG, "🕐 NTP estado: habilitado=%d sincronizado=%d reachability=%u sync_status=%d",
               esp_sntp_enabled() ? 1 : 0,
               isSynchronized() ? 1 : 0,
               static_cast<unsigned>(esp_sntp_getreachability(0)),
               static_cast<int>(sntp_get_sync_status()));

    const char* srv = esp_sntp_getservername(0);
    const ip_addr_t* ip = esp_sntp_getserver(0);
    if (ip)
    {
        char ipbuf[48];
        ipaddr_ntoa_r(ip, ipbuf, sizeof(ipbuf));
        printUartI(LOG_TAG, "🕐 NTP estado: servidor='%s' IP='%s' hora='%s'",
                   srv ? srv : "(null)", ipbuf, getLocalTimeString().c_str());
    }
    else
    {
        printUartI(LOG_TAG, "🕐 NTP estado: servidor='%s' IP='(sin resolver)' hora='%s'",
                   srv ? srv : "(null)", getLocalTimeString().c_str());
    }
}

#endif // CONFIG_COMPILE_WITH_NETWORK == 1
