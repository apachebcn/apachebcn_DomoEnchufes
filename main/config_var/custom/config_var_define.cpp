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


#include <cstring>

#include "print_uart/print_uart.h"
#include "../config_var.h"
#include "config_var_define.h"
#include "helpers.h"
#include "ota_update/custom/config.h"
#include "eprom/eprom.h"


configVarMemStruct configVarMem[CONFIG_VAR_TOTAL_ITEMS];


static_assert(CONFIG_VAR_TOTAL_ITEMS * sizeof(configVarMemStruct) <= 20 * 1024,
              "configVarMem[] es demasiado grande para el DRAM del ESP32: "
              "revisa CONFIG_VAR_TOTAL_ITEMS en config_var_define.h");

const char* configVarGroupsNames[] = {
    "General",
    "Network",
    "Webserver",
    "Buttons",
    "OTA",
    "Debug",
};


void ConfigVar::loadMap()
{
    printUart("ConfigVar::loadMap started");
    _globalConfigNumLoaded = 0;


    /*
        GENERAL
    */

    // CFG_ID es un contador que sube en cada guardado. El max NO puede ser 1:
    // getValueIntByName recortaría el valor a 1 (contador clavado) y
    // getValueByName lo truncaría como longitud de string a 1 carácter.
    // max = -1 se interpreta en config_var como "sin límite superior" (infinito):
    // el contador sube hasta el máximo del tipo int32 y entonces ROTA al mínimo (0).
    addVar("General", 50, "CFG_ID", CONFIG_VALUE_TYPE_INTEGER, "0", 0, -1);

    // CFG_DATE guarda la fecha y hora LOCAL del último guardado de
    // configuración, en sincronía con el contador CFG_ID. Formato
    // "YYYY-MM-DD HH:MM:SS" (Ntp.getLocalTimeString()). Se usa STRING porque
    // el INTEGER en EPROM es int16 (máx 32767) y no cabe un epoch (~1.7e9);
    // además así se guarda la hora local real, sin ambigüedad de zona horaria.
    // max=0 = longitud sin límite.
    addVar("General", 51, "CFG_DATE", CONFIG_VALUE_TYPE_STRING, "", 0, 0);


	addVar("General", 55, "CFG_INTERFACE_ENABLE", CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
    // CFG_BEEP_ON_BUTTON mantiene el id 60 para no romper el valor ya guardado
    // en NVS (cfg_60). CFG_BEEP_ON_BOOT es nueva y usa un id libre (62).
    addVar("General", 60, "CFG_BEEP_ON_BUTTON", CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
    addVar("General", 62, "CFG_BEEP_ON_BOOT", CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);


	/*
        NETWORK
    */
    #if CONFIG_COMPILE_WITH_NETWORK == 1
        addVar("Network", 100, "CFG_NETWORK_WIFI_ENABLE", CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
        addVar("Network", 110, "CFG_NETWORK_WIFI_SSID", CONFIG_VALUE_TYPE_STRING, "", 0, 50);
        addVar("Network", 120, "CFG_NETWORK_WIFI_PASSWORD", CONFIG_VALUE_TYPE_STRING, "", 0, 50);
        addVar("Network", 130, "CFG_NETWORK_HOSTNAME", CONFIG_VALUE_TYPE_STRING, "domoenchufes", 0, 0);
        addVar("Network", 140, "CFG_NETWORK_DINAMIC_ENABLE", CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
        addVar("Network", 150, "CFG_NETWORK_DINAMIC_IP", CONFIG_VALUE_TYPE_STRING, "192.168.1.115", 0, 15);
        addVar("Network", 160, "CFG_NETWORK_DINAMIC_MASK", CONFIG_VALUE_TYPE_STRING, "255.255.255.0", 0, 15);
        addVar("Network", 170, "CFG_NETWORK_DINAMIC_GATEWAY", CONFIG_VALUE_TYPE_STRING, "192.168.1.1", 0, 15);
        addVar("Network", 180, "CFG_NETWORK_DINAMIC_DNS", CONFIG_VALUE_TYPE_STRING, "8.8.8.8", 0, 15);

        // NTP (sincronización de hora)
        addVar("Network", 181, "CFG_NTP_ENABLE", CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
        addVar("Network", 182, "CFG_NTP_SERVER", CONFIG_VALUE_TYPE_STRING, "pool.ntp.org", 0, 50);
        // Zona horaria: 0..108 (listado completo mundial en ntp.cpp kTimezoneTable
        // y en vps_files/assets/js/config_network.js NTP_TZ_PRESETS)
        addVar("Network", 183, "CFG_NTP_TZ_PRESET", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 108);
        // Servidores configurables (assets css/js y OTA). Los defaults vienen de
        // los #define compilados para no duplicar las URLs.
        addVar("Network", 184, "CFG_VPS_SERVER_ASSETS", CONFIG_VALUE_TYPE_STRING, VPS_SERVER_ASSETS_DEFAULT, 0, 255);
        addVar("Network", 185, "CFG_OTA_URL", CONFIG_VALUE_TYPE_STRING, OTA_SERVER_URL_DEFAULT, 0, 255);
        addVar("Network", 190, "CFG_NETWORK_APIKEY", CONFIG_VALUE_TYPE_STRING, "APIKEY1234567890", 0, 32);
	#endif


    /*
        WEBSERVER
    */
    #if CONFIG_COMPILE_WITH_NETWORK == 1
        addVar("Webserver", 300, "CFG_NETWORK_WEBSERVER_ENABLE", CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
        addVar("Webserver", 310, "CFG_NETWORK_WEBSERVER_USER", CONFIG_VALUE_TYPE_STRING, "admin", 0, 20);
        addVar("Webserver", 320, "CFG_NETWORK_WEBSERVER_PASS", CONFIG_VALUE_TYPE_STRING, "admin", 0, 20);
    #endif



    /*
        BUTTONS
    */
	// ---------------- Botón 1 ----------------
	addVar("Buttons", 1000, "CFG_BUTTON1_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1010, "CFG_BUTTON1_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 1", 0, 20);
	addVar("Buttons", 1020, "CFG_BUTTON1_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1030, "CFG_BUTTON1_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1040, "CFG_BUTTON1_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1050, "CFG_BUTTON1_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1060, "CFG_BUTTON1_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1070, "CFG_BUTTON1_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1080, "CFG_BUTTON1_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 2 ----------------
	addVar("Buttons", 1100, "CFG_BUTTON2_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1110, "CFG_BUTTON2_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 2", 0, 20);
	addVar("Buttons", 1120, "CFG_BUTTON2_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1130, "CFG_BUTTON2_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1140, "CFG_BUTTON2_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1150, "CFG_BUTTON2_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1160, "CFG_BUTTON2_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1170, "CFG_BUTTON2_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1180, "CFG_BUTTON2_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 3 ----------------
	addVar("Buttons", 1200, "CFG_BUTTON3_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1210, "CFG_BUTTON3_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 3", 0, 20);
	addVar("Buttons", 1220, "CFG_BUTTON3_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1230, "CFG_BUTTON3_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1240, "CFG_BUTTON3_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1250, "CFG_BUTTON3_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1260, "CFG_BUTTON3_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1270, "CFG_BUTTON3_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1280, "CFG_BUTTON3_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 4 ----------------
	addVar("Buttons", 1300, "CFG_BUTTON4_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1310, "CFG_BUTTON4_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 4", 0, 20);
	addVar("Buttons", 1320, "CFG_BUTTON4_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1330, "CFG_BUTTON4_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1340, "CFG_BUTTON4_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1350, "CFG_BUTTON4_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1360, "CFG_BUTTON4_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1370, "CFG_BUTTON4_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1380, "CFG_BUTTON4_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 5 ----------------
	addVar("Buttons", 1400, "CFG_BUTTON5_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1410, "CFG_BUTTON5_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 5", 0, 20);
	addVar("Buttons", 1420, "CFG_BUTTON5_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1430, "CFG_BUTTON5_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1440, "CFG_BUTTON5_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1450, "CFG_BUTTON5_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1460, "CFG_BUTTON5_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1470, "CFG_BUTTON5_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1480, "CFG_BUTTON5_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 6 ----------------
	addVar("Buttons", 1500, "CFG_BUTTON6_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1510, "CFG_BUTTON6_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 6", 0, 20);
	addVar("Buttons", 1520, "CFG_BUTTON6_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1530, "CFG_BUTTON6_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1540, "CFG_BUTTON6_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1550, "CFG_BUTTON6_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1560, "CFG_BUTTON6_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1570, "CFG_BUTTON6_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1580, "CFG_BUTTON6_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 7 ----------------
	addVar("Buttons", 1600, "CFG_BUTTON7_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1610, "CFG_BUTTON7_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 7", 0, 20);
	addVar("Buttons", 1620, "CFG_BUTTON7_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1630, "CFG_BUTTON7_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1640, "CFG_BUTTON7_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1650, "CFG_BUTTON7_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1660, "CFG_BUTTON7_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1670, "CFG_BUTTON7_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1680, "CFG_BUTTON7_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 8 ----------------
	addVar("Buttons", 1700, "CFG_BUTTON8_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1710, "CFG_BUTTON8_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 8", 0, 20);
	addVar("Buttons", 1720, "CFG_BUTTON8_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1730, "CFG_BUTTON8_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1740, "CFG_BUTTON8_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1750, "CFG_BUTTON8_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1760, "CFG_BUTTON8_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1770, "CFG_BUTTON8_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1780, "CFG_BUTTON8_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 9 ----------------
	addVar("Buttons", 1800, "CFG_BUTTON9_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1810, "CFG_BUTTON9_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 9", 0, 20);
	addVar("Buttons", 1820, "CFG_BUTTON9_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1830, "CFG_BUTTON9_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1840, "CFG_BUTTON9_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1850, "CFG_BUTTON9_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1860, "CFG_BUTTON9_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1870, "CFG_BUTTON9_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1880, "CFG_BUTTON9_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 10 ----------------
	addVar("Buttons", 1900, "CFG_BUTTON10_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 1910, "CFG_BUTTON10_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 10", 0, 20);
	addVar("Buttons", 1920, "CFG_BUTTON10_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 1930, "CFG_BUTTON10_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1940, "CFG_BUTTON10_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1950, "CFG_BUTTON10_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 1960, "CFG_BUTTON10_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 1970, "CFG_BUTTON10_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 1980, "CFG_BUTTON10_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 11 ----------------
	addVar("Buttons", 2000, "CFG_BUTTON11_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 2010, "CFG_BUTTON11_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 11", 0, 20);
	addVar("Buttons", 2020, "CFG_BUTTON11_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 2030, "CFG_BUTTON11_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 2040, "CFG_BUTTON11_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 2050, "CFG_BUTTON11_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 2060, "CFG_BUTTON11_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 2070, "CFG_BUTTON11_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 2080, "CFG_BUTTON11_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón 12 ----------------
	addVar("Buttons", 2100, "CFG_BUTTON12_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "1", 0, 1);
	addVar("Buttons", 2110, "CFG_BUTTON12_NAME",
			CONFIG_VALUE_TYPE_STRING, "Botón 12", 0, 20);
	addVar("Buttons", 2120, "CFG_BUTTON12_LONG_PRESS_PROPAGATE",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);
	addVar("Buttons", 2130, "CFG_BUTTON12_TIMER_ON_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 2140, "CFG_BUTTON12_TIMER_ON_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 2150, "CFG_BUTTON12_TIMER_ON_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);
	addVar("Buttons", 2160, "CFG_BUTTON12_TIMER_OFF_ENABLE",
			CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
	addVar("Buttons", 2170, "CFG_BUTTON12_TIMER_OFF_DAYS",
			CONFIG_VALUE_TYPE_STRING, "1111111", 0, 7);
	addVar("Buttons", 2180, "CFG_BUTTON12_TIMER_OFF_TIME",
			CONFIG_VALUE_TYPE_TIME, "00:00", 0, 0);

	// ---------------- Botón APAGAR (SWOFF) ----------------
	addVar("Buttons", 2200, "CFG_BUTTON_OFF_KEEP_ON",
			CONFIG_VALUE_TYPE_STRING, "000000000000", 0, 12);


    /*
    DEBUG
    */
    addVar("Debug", 10000, "CFG_LOG_LEVEL_ESP32", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    #if CONFIG_COMPILE_WITH_NETWORK == 1
        addVar("Debug", 10010, "CFG_LOG_LEVEL_NETWORK", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    #endif
    addVar("Debug", 10015, "CFG_INHIBITE_RELAYS", CONFIG_VALUE_TYPE_BOOLEAN, "0", 0, 1);
    addVar("Debug", 10020, "CFG_LOG_LEVEL_BTN1", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10030, "CFG_LOG_LEVEL_BTN2", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10040, "CFG_LOG_LEVEL_BTN3", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10050, "CFG_LOG_LEVEL_BTN4", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10060, "CFG_LOG_LEVEL_BTN5", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10070, "CFG_LOG_LEVEL_BTN6", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10080, "CFG_LOG_LEVEL_BTN7", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10090, "CFG_LOG_LEVEL_BTN8", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10100, "CFG_LOG_LEVEL_BTN9", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10110, "CFG_LOG_LEVEL_BTN10", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10120, "CFG_LOG_LEVEL_BTN11", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10130, "CFG_LOG_LEVEL_BTN12", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);
    addVar("Debug", 10140, "CFG_LOG_LEVEL_BTN13", CONFIG_VALUE_TYPE_INTEGER, "0", 0, 4);


    _varMemLastNum = _globalConfigNumLoaded;

	printUart("✅ Total config items: %d (max: %d)", _varMemLastNum, CONFIG_VAR_TOTAL_ITEMS);
}


const char* ConfigVar::_getHelp(const char* name)
{
    if (std::string(name) == "CFG_INTERFACE_ENABLE")
    {
        return "1 = placa interface conectada por RJ45 (botones y LEDs fisicos). 0 = desconectada: no se configuran los GPIO del bus y los botones solo se manejan por web. Se aplica al guardar (en caliente, sin reiniciar)";
    }

    if (std::string(name) == "CFG_BEEP_ON_BOOT")
    {
        return "1 = el zumbador emite la secuencia de pitidos al arrancar. 0 = arranque en silencio";
    }

    if (std::string(name) == "CFG_NTP_TZ_PRESET")
    {
        return "Zona horaria (0..108): listado completo mundial en página Red > HORA (NTP). 0=España, 19..27=América del Norte, 40=Chile, 41=Argentina, 82..108=UTC fijos";
    }

    if (std::string(name) == "CFG_NTP_SERVER")
    {
        return "Servidor de hora (NTP). Ej: pool.ntp.org";
    }

    if (std::string(name).rfind("CFG_LOG_LEVEL", 0) == 0)
    {
        return "[0 = Nada] [1 = Error] [2 = Warning & Error] [3 = Info & Error & Waring] [4 = Debug & Info & Error & Waring]";
    }

    // Botones: los ids de todos los botones comparten los mismos sufijos
    std::string varName(name);

    if (varName == "CFG_BUTTON_OFF_KEEP_ON")
    {
        return "12 bits, uno por botón: con pulsación LARGA del botón APAGAR se apaga todo excepto los enchufes con bit a 1. Ej. '000000000011' mantiene encendidos los botones 1 y 2 en la pulsación larga";
    }

    if (varName.find("_LONG_PRESS_PROPAGATE") != std::string::npos)
    {
        return "12 bits, uno por botón: al pulsar LARGO este botón se encienden los botones con bit a 1. Ej. '001100000000' enciende los botones 3 y 4";
    }

    if (varName.find("_TIMER_ON_DAYS") != std::string::npos || varName.find("_TIMER_OFF_DAYS") != std::string::npos)
    {
        return "7 bits, uno por día de la semana (L M X J V S D). Ej. '0000011' = sábado y domingo";
    }

    if (varName.find("_TIMER_ON_TIME") != std::string::npos || varName.find("_TIMER_OFF_TIME") != std::string::npos)
    {
        return "Hora local de la acción, formato HH:MM (00:00..23:59)";
    }

    if (varName.find("_TIMER_ON_ENABLE") != std::string::npos)
    {
        return "Encender el botón automáticamente a la hora indicada en TIMER_ON_TIME";
    }

    if (varName.find("_TIMER_OFF_ENABLE") != std::string::npos)
    {
        return "Apagar el botón automáticamente a la hora indicada en TIMER_OFF_TIME";
    }

    if (varName.rfind("CFG_BUTTON", 0) == 0 && varName.find("_ENABLE") != std::string::npos)
    {
        return "Habilita el botón (y lo muestra en HOME)";
    }

    if (varName.rfind("CFG_BUTTON", 0) == 0 && varName.find("_NAME") != std::string::npos)
    {
        return "Nombre del botón que se muestra en HOME";
    }

    return "";
}
