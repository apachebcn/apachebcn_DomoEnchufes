/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * DEFINICIONES DEL PROYECTO (lo único a tocar al reutilizar el módulo):
 *  - Bus del panel (placa interface): 165 de entradas + 595 de LEDs, CLOCK/LATCH compartidos
 *  - Botones conectados a cada entrada 165 (chip, bit)
 *  - LEDs del panel: 12 LEDs de botón + 1 LED de estado WiFi, todos en el 595 del panel
 *
 * Los 595 de relés de la placa main son independientes: van en el módulo relays595,
 * con CLOCK, LATCH, DATA y /OE propios.
 */
#include "CONFIG.h"
#pragma once

#include "../shiftbus.h"
#include "../shiftleds.h"


// ===================== Bus del panel (placa interface, por RJ45) =====================
// El panel se pone o se quita sin recompilar: lo decide en tiempo de ejecución la
// variable de configuración CFG_INTERFACE_ENABLE (grupo General). Se aplica en
// caliente con shiftbusApplyConfig() (al guardar en /config_test_interface).
//   1 = panel conectado: se configuran los pines de abajo
//   0 = panel desconectado: los pines quedan en alta impedancia (los botones
//       siguen existiendo para la web)
//
// ⚠️ PRERREQUISITO ELÉCTRICO para poder quitar el panel con CFG_INTERFACE_ENABLE = 1:
//     sin panel, el Q7 del último 74HC165 no existe y PANEL_DATA_16S_SERIAL (GPIO33)
//     queda al aire -> se leerían pulsaciones fantasma (y conmutarían relés).
//     Hace falta una resistencia PULL-DOWN EXTERNA de 10k entre GPIO33 y GND
//     EN LA PLACA MAIN (no en la placa interface: si va allí, se va con el cable).
//
// ⚠️ Estos GPIO no pueden coincidir con los del 595 de relés
//     (relays595/custom/relays595_define.h usa 23/22/21/19).
#define SB_PANEL_PIN_LOAD       26  // LATCH_PANEL -> /PL de los 165 y RCLK de los 595
#define SB_PANEL_PIN_CLOCK      27  // CLOCK_PANEL -> CLK de los 165 y 595

#define SB_PANEL_CHIP_COUNT_165 2   // USW1 + USW2 -> 16 entradas (se usan 12)
#define SB_PANEL_PIN_DATA_165   33  // PANEL_DATA_16S_SERIAL -> Q7 de USW2 (+ PULL-DOWN 10k a GND en la placa main)
#define SB_PANEL_ACTIVE_LOW_165 0   // 0 = SWx a 3V3 con pull-down 4K7

#define SB_PANEL_CHIP_COUNT_595 2   // ULEDS1 + ULEDS2 (16 salidas)
#define SB_PANEL_PIN_DATA_595   25  // PANEL_DATA_595 -> SER de ULEDS1
#define SB_PANEL_PIN_ENABLE_595 SHIFTBUS_NO_ENABLE  // /OE de los ULEDS va fijo en la placa

// ===================== LEDs del panel (sobre la cadena 595) =====================
#define SB_PANEL_LED_CHAIN      0   // Cadena del bus donde cuelgan los LEDs
#define SB_PANEL_LED_COUNT      13  // LED 1..12 = botón/relé n, LED 13 = estado WiFi
#define SB_PANEL_LED_WIFI       13  // LED de estado del WiFi

// Mapa LED lógico (1..13) -> bit de la cadena 595, según el esquema de la placa
// interface. Los LEDs NO cuelgan en orden de las salidas:
//   ULEDS1 (bits 0..7)   QA=LED13  QB=LED8  QC=LED2   QD=LED7  QE=LED3  QF=LED9  QG=LED1  QH=-
//   ULEDS2 (bits 8..15)  QA=LED4   QB=LED6  QC=LED12  QD=LED11 QE=LED5  QF=LED10 QG=-     QH=-
// El bit 0 es la primera salida de la cadena (QA del 595 más cercano al ESP32).
#define SB_PANEL_LED_BITS { 6, 2, 4, 8, 12, 9, 3, 1, 5, 13, 11, 10, 0 }

// Fin de la descarga OTA (shiftbusPanelLedsBlink / shiftbusOtaDownloadActive):
// si no llega una petición nueva en este tiempo, se da por terminada, los 165
// vuelven a leerse y los LEDs a mostrar el estado de los relés. Cubre la descarga
// que acaba en error (si acaba bien, el equipo se reinicia).
#define SB_OTA_DOWNLOAD_TIMEOUT_MS 5000


// ===================== Botones sobre las entradas 165 =====================
// chip 0 = USW1, chip 1 = USW2. bit 0 = D0 del chip, bit 7 = D7.
// Cableado de la placa:
//   USW1 D0..D7 = SW7, SW1, SW8, SW2, SW3, SW9, SW4, SW10
//   USW2 D0..D3 = SW5, SW11, SW12, SW6  (D4, D5 y D6 libres; D7 = SWOFF)
#define BUTTON_1_CHIP       0       // USW1 - D1
#define BUTTON_1_BIT        1
#define BUTTON_2_CHIP       0       // USW1 - D3
#define BUTTON_2_BIT        3
#define BUTTON_3_CHIP       0       // USW1 - D4
#define BUTTON_3_BIT        4
#define BUTTON_4_CHIP       0       // USW1 - D6
#define BUTTON_4_BIT        6
#define BUTTON_5_CHIP       1       // USW2 - D0
#define BUTTON_5_BIT        0
#define BUTTON_6_CHIP       1       // USW2 - D3
#define BUTTON_6_BIT        3
#define BUTTON_7_CHIP       0       // USW1 - D0
#define BUTTON_7_BIT        0
#define BUTTON_8_CHIP       0       // USW1 - D2
#define BUTTON_8_BIT        2
#define BUTTON_9_CHIP       0       // USW1 - D5
#define BUTTON_9_BIT        5
#define BUTTON_10_CHIP      0       // USW1 - D7
#define BUTTON_10_BIT       7
#define BUTTON_11_CHIP      1       // USW2 - D1
#define BUTTON_11_BIT       1
#define BUTTON_12_CHIP      1       // USW2 - D2
#define BUTTON_12_BIT       2

// Botones 1..12 = relés/LEDs 1..12 (los siguientes no controlan ningún relé)
#define SB_RELAY_BUTTON_COUNT 12

#define BUTTON_LONG_PRESS_SECONDS 2

// ===================== Botón físico SWOFF (sin acción propia) =====================
// No controla relé y ninguna pulsación hace nada: la actualización OTA solo se
// lanza desde la web del ESP32.
#define BUTTON_SWOFF_NAME   "ButtonOff"
#define BUTTON_SWOFF_CHIP   1       // USW2 - D7
#define BUTTON_SWOFF_BIT    7


// ===================== API del proyecto =====================
// Bus del panel (165 + 595 de LEDs)
ShiftBusClass& shiftbusPanel();

// LEDs del panel (cadena SB_PANEL_LED_CHAIN del bus)
ShiftLedsClass& panelLeds();

// Estado real de un enchufe (1..SB_RELAY_BUTTON_COUNT): se lee del 595 de
// relés de la placa main, que es lo que está físicamente activo.
bool shiftbusPlugIsOn(uint8_t relay);

// Segundos que lleva encendido un enchufe (1..SB_RELAY_BUTTON_COUNT); 0 si
// está apagado. El instante de encendido se guarda al conmutar el relé.
uint32_t shiftbusPlugOnSeconds(uint8_t relay);

// Registra el estado de un enchufe para llevar su contador ON (lo llaman las
// acciones al conmutar y la sincronización con los relés).
void shiftbusPlugNoteState(uint8_t relay, bool on);

// Vuelca el estado de los relés a los botones y a los LEDs del panel.
// force = true lo aplica siempre (al reconfigurar la placa); false solo cuando
// la palabra de relés ha cambiado (se llama en cada lectura del bus).
void shiftbusSyncPlugsWithRelays(bool force);

// Parpadeo de los LEDs del panel (cadena 595 de la placa interface), usado
// mientras dura una descarga OTA: on = todos encendidos, false = todos apagados.
// Escribe la cadena en el acto desde quien la llama (no depende del timer).
void shiftbusPanelLedsBlink(bool on);

// Descarga OTA: mientras está activa, el timer del bus no lee los 165 (con la
// flash ocupada dan pulsaciones fantasma que conmutan relés) ni reescribe los LEDs.
// Start se llama antes de conectar (cubre también el borrado de la partición);
// End cuando la descarga termina sin reiniciar (error). Si la descarga se queda
// sin avanzar SB_OTA_DOWNLOAD_TIMEOUT_MS, se da por terminada igualmente.
void shiftbusOtaDownloadStart();
void shiftbusOtaDownloadEnd();
bool shiftbusOtaDownloadActive();

// LED lógico (1..SB_PANEL_LED_COUNT) que cuelga de un bit de la cadena de LEDs,
// o -1 si ese bit no tiene LED (vista de test de hardware)
int8_t panelLedOfBit(uint8_t bit);

// Configura el bus del panel si CFG_INTERFACE_ENABLE = 1 y registra los botones
// (los botones se registran siempre, también sin panel, para que la web los use)
// Configura el bus del panel según CFG_INTERFACE_ENABLE. Se puede llamar en
// caliente (por ejemplo desde la web al guardar): detiene la lectura, borra los
// botones registrados y vuelve a montarlo todo.
void shiftbusApplyConfig();

void shiftbusSetup();

// Registra los botones del proyecto en el bus del panel
void shiftbusDefines();

// Apaga todos los relés y deja los 12 estados lógicos a OFF
void shiftbusAllOff();
