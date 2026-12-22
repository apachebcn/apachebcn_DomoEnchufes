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


#include "./serial_input_command_define_help.h"

std::vector<helpEntry> helpEntries;

void initHelpEntries()
{
    // CONFIG
    helpEntries.push_back({"CONFIG", "CONFIG GET {variable}", "Obtiene el valor de una variable-config"});
    helpEntries.push_back({"CONFIG", "CONFIG GETID {variable_id}", "Obtiene el valor de una variable-config mencionándola por su ID"});
    helpEntries.push_back({"CONFIG", "CONFIG SET {variable}={value}", "Asigna un valor a una variable-config"});
    helpEntries.push_back({"CONFIG", "CONFIG SETID {variable_id}={value}", "Asigna un valor a una variable-config mencionándola por su ID"});
    helpEntries.push_back({"CONFIG", "CONFIG LIST", "Lista todas las variables-config"});
    helpEntries.push_back({"CONFIG", "CONFIG LIST {palabra}", "Lista todas las variables-config con coincidencia {palabra}"});
    helpEntries.push_back({"CONFIG", "CONFIG EXTENDLIST", "Lista todas las variables-config con todos los valores de la estructura"});
    helpEntries.push_back({"CONFIG", "CONFIG EXTENDLIST {palabra}", "Lista todas las variables-config con todos los valores de la estructura (con coincidencia {palabra})"});

    // EPROM
    helpEntries.push_back({"EPROM", "EPROM RELOAD", "Recarga la configuración. Perderás los cambios hechos con CONFIG SET si no los has guardado"});
    helpEntries.push_back({"EPROM", "EPROM SAVE", "Guarda la configuración actual"});
    helpEntries.push_back({"EPROM", "EPROM CLEAR", "Resetea la configuración a valores de fábrica"});
    helpEntries.push_back({"EPROM", "EPROM CLEAR KEEP NETWORK", "Resetea la configuración excepto las variables de Red"});

    // WIFI
    #if CONFIG_COMPILE_WITH_NETWORK == 1
        helpEntries.push_back({"WIFI", "WIFI STATUS", "Muestra el estado del WiFi y la configuración de red"});
        helpEntries.push_back({"WIFI", "WIFI SCAN", "Escanea redes WiFi cercanas"});
        helpEntries.push_back({"WIFI", "WIFI CONNECT", "Intenta conectar al WiFi configurado"});
        helpEntries.push_back({"WIFI", "WIFI DISCONNECT", "Desconecta el WiFi"});
    #endif

    // TEST
    helpEntries.push_back({"TEST", "TEST TASKS", "Test de tareas: muestra información de uso de memoria y stack de las tareas"});
    helpEntries.push_back({"TEST", "TEST RELAYS", "Recorre los relés 1..12 uno a uno (500 ms cada uno), luego todos ON/OFF"});
    helpEntries.push_back({"TEST", "TEST LEDS", "Enciende todos los LEDs 2 s y los apaga (placa principal y placa interface si está activada)"});

    // UPDATE
    helpEntries.push_back({"UPDATE", "VERSION", "Muestra la versión actual del firmware"});
    #if CONFIG_COMPILE_WITH_NETWORK == 1
        helpEntries.push_back({"UPDATE", "OTA VERSION", "Muestra la última versión del firmware desde el servidor OTA"});
        helpEntries.push_back({"UPDATE", "OTA UPDATE", "Descarga y actualiza el firmware desde el servidor OTA"});
    #endif

    //ESP32 LOGGER
    helpEntries.push_back({"LOGGER", "LOG GENERAL {level}", "Establece el nivel de log general. (0-4)"});

    helpEntries.push_back({"LOGGER", "LOG NETWORK {level}", "Establece el nivel de log de NETWORK. (0-4)"});

    // OTHER
    helpEntries.push_back({"OTHER", "MEMFREE", "Muestra la memoria libre en bytes"});
    helpEntries.push_back({"OTHER", "REBOOT", "Reinicia la placa (como si se apagara y encendiera)"});

}
