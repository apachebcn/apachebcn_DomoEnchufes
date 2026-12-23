/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_timer.h"

#include "./shiftbus_define.h"
#include "../shiftbus.h"
#include "../shiftbus_timer.h"
#include "config_var/config_var.h"
#include "print_uart/print_uart.h"
#include "relays595/relays595.h"
#include "print_uart/custom/levels.h"


static_assert(SB_PANEL_CHIP_COUNT_165 <= SHIFTBUS_MAX_CHIPS,
              "SB_PANEL_CHIP_COUNT_165 fuera del rango soportado por SHIFTBUS_MAX_CHIPS");
static_assert(SB_PANEL_LED_COUNT <= 16,
              "SB_PANEL_LED_COUNT no cabe en los 16 bits de la cadena de LEDs");
static_assert(SB_PANEL_LED_CHAIN == 0,
              "panelConfig declara una sola cadena 595 (índice 0)");

// Mapa LED -> bit de la cadena (ver SB_PANEL_LED_BITS)
static const uint8_t s_panelLedBits[SB_PANEL_LED_COUNT] = SB_PANEL_LED_BITS;
static_assert(sizeof(s_panelLedBits) == SB_PANEL_LED_COUNT,
              "SB_PANEL_LED_BITS debe tener una entrada por LED");

static ShiftBusClass s_panel;
static ShiftLedsClass s_panelLeds;

static const ShiftBusConfig panelConfig =
{
    SB_PANEL_PIN_LOAD,              // pinLoad
    SB_PANEL_PIN_CLOCK,             // pinClock
    SB_PANEL_CHIP_COUNT_165,        // chipCount165
    SB_PANEL_PIN_DATA_165,          // pinData165
    (SB_PANEL_ACTIVE_LOW_165 != 0), // activeLow165
    1,                              // chainCount595
    {
        { SB_PANEL_CHIP_COUNT_595, SB_PANEL_PIN_DATA_595, SB_PANEL_PIN_ENABLE_595 }   // chain 0: LEDs
    }
};


ShiftBusClass& shiftbusPanel()
{
    return s_panel;
}


ShiftLedsClass& panelLeds()
{
    return s_panelLeds;
}


bool shiftbusPlugIsOn(uint8_t relay)
{
    ShiftButtonClass* button = (relay >= 1) ? s_panel.getButton(relay - 1) : nullptr;

    if (relay >= 1 && relay <= SB_RELAY_BUTTON_COUNT && Relays595.isReady())
    {
        return ((Relays595.getWord() >> (relay - 1)) & 0x01) != 0;
    }

    return (button != nullptr) && button->getStateOn();
}


// Instante de encendido (ms desde el arranque) de cada enchufe; 0 = apagado.
// Se lee desde la tarea HTTP y se escribe desde la del bus: el critical protege
// el int64 (en ESP32 son dos accesos de 32 bits).
static int64_t s_plugOnSinceMs[SB_RELAY_BUTTON_COUNT] = { 0 };
static portMUX_TYPE s_plugOnMux = portMUX_INITIALIZER_UNLOCKED;


void shiftbusPlugNoteState(uint8_t relay, bool on)
{
    if (relay < 1 || relay > SB_RELAY_BUTTON_COUNT)
    {
        return;
    }

    const int64_t nowMs = esp_timer_get_time() / 1000;

    portENTER_CRITICAL(&s_plugOnMux);
    int64_t& sinceMs = s_plugOnSinceMs[relay - 1];
    if (!on)
    {
        sinceMs = 0;
    }
    else if (sinceMs == 0)
    {
        sinceMs = nowMs;
    }
    portEXIT_CRITICAL(&s_plugOnMux);
}


uint32_t shiftbusPlugOnSeconds(uint8_t relay)
{
    if (relay < 1 || relay > SB_RELAY_BUTTON_COUNT)
    {
        return 0;
    }

    int64_t sinceMs = 0;
    portENTER_CRITICAL(&s_plugOnMux);
    sinceMs = s_plugOnSinceMs[relay - 1];
    portEXIT_CRITICAL(&s_plugOnMux);

    if (sinceMs <= 0)
    {
        return 0;
    }

    const int64_t elapsedMs = (esp_timer_get_time() / 1000) - sinceMs;
    if (elapsedMs <= 0)
    {
        return 0;
    }

    return static_cast<uint32_t>(elapsedMs / 1000);
}


// Vuelca la palabra de relés a los botones y a los LEDs del panel, para que la
// web, el estado lógico y los LEDs cuenten lo mismo que los relés físicos.
static void shiftbusSyncPlugs(uint16_t relayWord)
{
    for (uint8_t i = 0; i < SB_RELAY_BUTTON_COUNT; ++i)
    {
        const bool on = ((relayWord >> i) & 0x01) != 0;
        ShiftButtonClass* button = s_panel.getButton(i);

        shiftbusPlugNoteState(static_cast<uint8_t>(i + 1), on);

        if (button != nullptr)
        {
            button->setStateOn(on);
        }

        if ((i + 1) <= SB_PANEL_LED_COUNT)
        {
            s_panelLeds.set(static_cast<uint8_t>(i + 1), on);
        }
    }
}


// Parpadeo de los LEDs del panel durante la descarga OTA.
// Escribe la cadena desde la propia tarea que descarga (se ve al instante, sin
// depender del timer del bus) y deja marcada la descarga para que el timer no
// toque los LEDs ni lea los 165 mientras dura.
static volatile bool s_otaDownloadActive = false;
static volatile uint32_t s_otaDownloadLastMs = 0;   // uint32: lectura atómica en el ESP32


// La descarga empieza aquí, antes de conectar y de borrar la partición OTA: en
// ese rato (que puede durar segundos) tampoco se pueden leer los 165, porque con
// la flash ocupada dan pulsaciones fantasma y los relés conmutan solos.
void shiftbusOtaDownloadStart()
{
    s_otaDownloadActive = true;
    s_otaDownloadLastMs = 0;    // todavía sin parpadeos: el tiempo no corre
    printUartI(LOG_TAG_BUTTONS, "descarga OTA: no se leen los 165 hasta que termine");
}


void shiftbusOtaDownloadEnd()
{
    if (!s_otaDownloadActive)
    {
        return;
    }

    s_otaDownloadActive = false;
    s_otaDownloadLastMs = 0;
    printUartI(LOG_TAG_BUTTONS, "fin de la descarga OTA: vuelven los LEDs y los botones");
}


void shiftbusPanelLedsBlink(bool on)
{
    s_otaDownloadActive = true;
    s_otaDownloadLastMs = (uint32_t)(esp_timer_get_time() / 1000);

    // Solo los LEDs de los botones (1..12): el LED 13 es el del WiFi y lo
    // controla wifi_events, así no se queda encendido al acabar.
    for (uint8_t led = 1; led <= SB_RELAY_BUTTON_COUNT; ++led)
    {
        s_panelLeds.set(led, on);
    }
}


bool shiftbusOtaDownloadActive()
{
    if (!s_otaDownloadActive)
    {
        return false;
    }

    // Fase previa (conexión y borrado de la partición): sin parpadeos todavía,
    // así que no caduca por tiempo.
    if (s_otaDownloadLastMs == 0)
    {
        return true;
    }

    const uint32_t nowMs = (uint32_t)(esp_timer_get_time() / 1000);

    if ((uint32_t)(nowMs - s_otaDownloadLastMs) < SB_OTA_DOWNLOAD_TIMEOUT_MS)
    {
        return true;
    }

    // Red de seguridad: la descarga se quedó sin avanzar sin avisar (el final
    // normal lo marca shiftbusOtaDownloadEnd).
    shiftbusOtaDownloadEnd();
    return false;
}


void shiftbusSyncPlugsWithRelays(bool force)
{
    static uint16_t lastWord = 0xFFFF;
    static bool blinking = false;
    const uint16_t word = Relays595.isReady() ? Relays595.getWord() : 0;

    if (shiftbusOtaDownloadActive())
    {
        // Los LEDs los manda el parpadeo: no se pisan desde aquí.
        blinking = true;
        lastWord = word;
        return;
    }

    if (blinking)
    {
        // Fin del parpadeo: se fuerza un volcado para devolver los LEDs a los relés.
        blinking = false;
        force = true;
    }

    if (!force && word == lastWord)
    {
        return;
    }

    if (word != lastWord)
    {
        printUartI(LOG_TAG_BUTTONS, "relés 0x%03X -> LEDs del panel", word);
    }

    lastWord = word;
    shiftbusSyncPlugs(word);
}


int8_t panelLedOfBit(uint8_t bit)
{
    for (uint8_t led = 1; led <= SB_PANEL_LED_COUNT; ++led)
    {
        if (s_panelLedBits[led - 1] == bit)
        {
            return (int8_t)led;
        }
    }

    return -1;
}


void shiftbusSetup()
{
    // Seguridad: al arrancar TODOS los relés apagados (son enchufes de mucha
    // potencia). No se recupera ningún estado anterior de los enchufes.
    if (Relays595.isReady())
    {
        Relays595.allOff();
        Relays595.setEnabled(true);
        Relays595.setInhibited(ConfigVar::getValueBoolByName("CFG_INHIBITE_RELAYS"));
        printUartI(LOG_TAG_BUTTONS, "arranque: todos los relés a OFF");
    }

    printUart("Pulsación larga configurada: %u s (%u ms)\n\r",
              (unsigned)BUTTON_LONG_PRESS_SECONDS,
              (unsigned)(BUTTON_LONG_PRESS_SECONDS * 1000));

    // Al arrancar no hay nada que detener: es el mismo camino que el cambio en caliente.
    shiftbusApplyConfig();
}


void shiftbusApplyConfig()
{
    // Se puede llamar en caliente desde la web: se detiene la lectura periódica y
    // se espera a que termine el callback en curso (si lo hay) antes de tocar los
    // botones y los pines. Los relés de la placa main son la verdad: su estado se
    // vuelca a los botones y a los LEDs del panel al final (y en cada lectura).
    const bool wasReady = s_panel.isReady();
    stopShiftBusTimer();
    if (wasReady)
    {
        vTaskDelay(pdMS_TO_TICKS(SHIFTBUS_READ_INTERVAL_MS * 2));
    }

    s_panel.clearButtons();

    // El panel es opcional en tiempo de ejecución: se conecta o se quita sin
    // recompilar. Con el panel ausente la línea de datos queda a 0 por la
    // resistencia de pull-down externa, así que se lee "ningún botón pulsado".
    if (ConfigVar::getValueBoolByName("CFG_INTERFACE_ENABLE"))
    {
        s_panel.setup(panelConfig);
        printUartI(LOG_TAG_BUTTONS, "placa interface conectada (CFG_INTERFACE_ENABLE = 1)");
    }
    else
    {
        s_panel.stop();
        printUartI(LOG_TAG_BUTTONS, "placa interface desconectada (CFG_INTERFACE_ENABLE = 0)");
    }

    s_panelLeds.setup(s_panel, SB_PANEL_LED_CHAIN, SB_PANEL_LED_COUNT, s_panelLedBits);

    shiftbusDefines();
    // Se fuerza siempre: reconfigurar la placa deja la cadena de LEDs a cero
    shiftbusSyncPlugsWithRelays(true);

    if (s_panel.isReady())
    {
        initShiftBusTimer();
    }
}


void shiftbusDefines()
{
    ShiftBusClass& panel = shiftbusPanel();

    panel.addButton(BUTTON_1_CHIP,  BUTTON_1_BIT,  "Button1",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_2_CHIP,  BUTTON_2_BIT,  "Button2",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_3_CHIP,  BUTTON_3_BIT,  "Button3",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_4_CHIP,  BUTTON_4_BIT,  "Button4",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_5_CHIP,  BUTTON_5_BIT,  "Button5",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_6_CHIP,  BUTTON_6_BIT,  "Button6",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_7_CHIP,  BUTTON_7_BIT,  "Button7",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_8_CHIP,  BUTTON_8_BIT,  "Button8",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_9_CHIP,  BUTTON_9_BIT,  "Button9",  BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_10_CHIP, BUTTON_10_BIT, "Button10", BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_11_CHIP, BUTTON_11_BIT, "Button11", BUTTON_LONG_PRESS_SECONDS);
    panel.addButton(BUTTON_12_CHIP, BUTTON_12_BIT, "Button12", BUTTON_LONG_PRESS_SECONDS);

    // SWOFF: no controla relé ni tiene acción (la OTA solo se lanza desde la web)
    panel.addButton(BUTTON_SWOFF_CHIP, BUTTON_SWOFF_BIT, BUTTON_SWOFF_NAME, BUTTON_LONG_PRESS_SECONDS);
}
