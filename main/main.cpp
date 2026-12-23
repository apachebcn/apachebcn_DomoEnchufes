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


static const char* LOG_TAG __attribute__((unused)) = "MAIN";


// Comprobar las definiciones de CONFIG_COMPILE_WITH_NETWORK
#ifndef CONFIG_COMPILE_WITH_NETWORK
    #error "CONFIG_COMPILE_WITH_NETWORK no está definido en CONFIG.h"
#endif

// Mensaje de compilación con CONFIG_COMPILE_WITH_NETWORK
#if CONFIG_COMPILE_WITH_NETWORK == 1
    #pragma message("Compilando con NETWORK")
#else
    #pragma message("Compilando sin NETWORK")
#endif


#include "VERSION.h"

#include <string.h>
#include "freertos/FreeRTOS.h"
#include "freertos/event_groups.h"
#include "freertos/task.h"
#include "esp_wifi.h"
#include "nvs.h"
#include "nvs_flash.h"
#include "esp_system.h"
#include "driver/uart.h"
#include "esp_private/esp_clk.h"
#include "esp_timer.h"
#include "driver/gpio.h"
#include <time.h>

#include "common_functions.h"
#include "tasks/tasks.h"

#include "config_var/config_var.h"

#include "print_uart/print_uart.h"

#include "serial_input_command/serial_input_command.h"

#include "relays595/relays595.h"
#include "relays595/custom/config.h"
#include "relays595/custom/relays595_selftest.h"

#include "shiftbus_165_595/shiftbus.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "shiftbus_165_595/shiftbus_timer.h"

#include "status_leds/custom/status_leds_define.h"
#include "beeper/custom/beeper_define.h"

#include "eprom/eprom.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1
    #include "wifi/wifi.h"
#endif


extern "C" void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
}


bool epromfButtonPressedAtStartup()
{
/*
	# TODO: PENDIENTE
	uint8_t segundos = 5;
    int64_t start = esp_timer_get_time();
    bool led_state = false;
	if (gpio_get_level((gpio_num_t)PIN_PCB_JUMPER_ERASE_EPROM) != 0) return false;
    do
    {
        vTaskDelay(pdMS_TO_TICKS(30));
        if ((esp_timer_get_time() - start) >= (1000000 * segundos))
        {
            printf("⚠️  MAIN: PCB-BUTTON RESET.\n\r");
            return true;
        }
        led_state = !led_state;
        if (led_state) LedError.setOn(); else LedError.setOff();
        ButtonEprom.read();
    } while (ButtonEprom.isPressed());
*/
    return false;
}


// Función principal
extern "C" void app_main()
{

    g_uartLogger.setupUart();

    printf("\n\r========================================\n\r");
    printf("APP: DomoEnchufes\n\r");
    printf("VERSION: %s\n\r", versionGetDisplay().c_str());
    printf("========================================\n\r");

    printf("⚡ CPU freq: %d MHz\n\r", esp_clk_cpu_freq()/1000000);
    printf("⚡ APB freq: %d MHz\n\r", esp_clk_apb_freq()/1000000);

    // Antes que nada: LED de alimentación encendido y testigos WiFi/OTA listos
    printf("📖 MAIN: INIT STATUS LEDS\n\r");
    statusLedsSetup();

    printf("📖 MAIN: INIT BEEPER\n\r");
    beeperSetup();

    // Init NVS (eprom)
    printf("📖 MAIN: INIT NVS\n\r");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND)
    {
        printf("❌❌❌ MAIN: Partición NVS corrupta o incompatible. Procediendo a borrado completo.\n\r");
        nvs_flash_erase();
        nvs_flash_init();
    }

    // Init config
    printf("📖 MAIN: INIT CONFIG\n\r");
    ConfigVar::loadMap();

    // Init serial commands
    printf("📖 MAIN: INIT SERIAL INPUT COMMANDS\n\r");
    SerialInputCommand::begin();

    printf("📖 MAIN: INIT RELAYS 595 (main)\n\r");
    Relays595.setup();

    #if RL595_SELFTEST == 1
        relays595SelfTest();   // no retorna
    #endif

    bool buttonResetPressed = epromfButtonPressedAtStartup();

    // Load config from eprom
    if (buttonResetPressed)
    {
        printf("⚠️ MAIN: LOAD CONFIG IGNORE (PCB-BUTTON RESET)\n\r");
    }
    else
    {
        printf("📖 MAIN: LOAD CONFIG FROM NVS\n\r");
        ConfigVar::loadFromEprom();
    }

    // El efecto de arranque depende de CFG_BEEP_ON_BOOT (ya cargado desde NVS)
    if (ConfigVar::getValueBoolByName("CFG_BEEP_ON_BOOT"))
    {
        printf("📖 MAIN: BEEPER STARTUP EFFECT\n\r");
        beeperStartupEffect();
    }
    else
    {
        printf("📖 MAIN: BEEPER STARTUP EFFECT SKIP (CFG_BEEP_ON_BOOT = 0)\n\r");
    }

    // El bus del panel depende de CONFIG CFG_INTERFACE_ENABLE, así que va después de la config
    printf("📖 MAIN: INIT SHIFT BUS (panel 165 + 595)\n\r");
    shiftbusSetup();

    if (shiftbusPanel().isReady())
    {
        initShiftBusTimer();
    }

    #if CONFIG_COMPILE_WITH_NETWORK == 1
    // INFO NTP al arrancar: hora del RTC (aún sin sincronizar) y configuración.
    // Aquí NO se inicia ninguna conexión: el SNTP arrancará cuando el WiFi se
    // conecte (hookWifiChangeToConnected -> Ntp.startSyncTask()).
    {
        time_t now = time(nullptr);
        struct tm tmi;
        if (now != static_cast<time_t>(-1) && localtime_r(&now, &tmi) != nullptr)
        {
            printUart("🕐 NTP arranque (info): hora RTC = %04d-%02d-%02d %02d:%02d:%02d (se sincronizará al conectar WiFi)",
                      tmi.tm_year + 1900, tmi.tm_mon + 1, tmi.tm_mday,
                      tmi.tm_hour, tmi.tm_min, tmi.tm_sec);
        }
        else
        {
            printUart("🕐 NTP arranque (info): hora RTC no disponible (se sincronizará al conectar WiFi)");
        }
        printUart("🕐 NTP arranque (info): config habilitado=%d servidor='%s' preset=%d",
                  ConfigVar::getValueBoolByName("CFG_NTP_ENABLE") ? 1 : 0,
                  ConfigVar::getValueByName("CFG_NTP_SERVER").c_str(),
                  ConfigVar::getValueIntByName("CFG_NTP_TZ_PRESET"));
    }
    #endif

    #if CONFIG_COMPILE_WITH_NETWORK == 1

        // Crear el loop global de eventos (usado por WiFi/HTTP/etc).
        // Si no creo esto aquí, da error de semaforos con el wifi y el webserver
        esp_err_t err = esp_event_loop_create_default();
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE)
		{
            printf("❌ MAIN: Error creando loop global: %s", esp_err_to_name(err));
            return;
        }
        printf("✅ MAIN: Loop global creado al inicio\n\r");

        printf("📖 MAIN: INIT WIFI\n\r");
        Wifi.connect();

    #endif

    loadTasks();
    // printTasks();

}
