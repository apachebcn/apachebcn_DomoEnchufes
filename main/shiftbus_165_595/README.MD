# `shiftbus_165_595` — bus mixto 165 + 595 del panel (ESP-IDF)

Módulo del **panel (placa interface)**: un par CLOCK/LATCH común a una cadena de
**entradas 74HC165** (con sus botones) y una cadena de **salidas 74HC595** (LEDs).

Los **595 de relés de la placa main son otro módulo** (`relays595`), independiente,
con su propio CLOCK/LATCH/DATA/OE.

```
shiftbus_165_595/
├── shiftbus.h / shiftbus.cpp              # ShiftBusClass - bus (165 + 595) y botones
├── shiftbutton.h / shiftbutton.cpp        # ShiftButtonClass - un botón sobre una entrada 165
├── shiftleds.h / shiftleds.cpp            # ShiftLedsClass - LEDs sobre una cadena 595
├── shiftbus_timer.h / shiftbus_timer.cpp  # lectura periódica del bus
└── custom/
    ├── config.h                           # límites, retardos, intervalo, DEBUG
    ├── shiftbus_define.h / .cpp           # pines del panel, botones y registro
    └── shiftbus_actions.h / .cpp          # acciones de pulsación corta/larga
```

## 🧠 Idea clave

CLOCK y LATCH son comunes a todos los chips del bus, así que cualquier operación los mueve
a todos. El bus lo tiene en cuenta por ti:

- `readInputs()` carga los 165, los desplaza, actualiza los botones y **reenvía el estado de
  la cadena de 595** (la lectura habría desplazado sus registros).
- `setOutput*()` reescribe la cadena completa con latch.
- Todas las operaciones están protegidas por un mutex recursivo: el timer de botones, la web,
  el WiFi y la OTA pueden escribir sin pisarse a mitad de una transacción.

Los LEDs tienen su propia capa (`ShiftLedsClass`, ver más abajo) que mantiene el estado
lógico y lo vuelca a la cadena 595.

## ⚙️ Activación

```c
#define SB_PANEL_ENABLED 1        // custom/shiftbus_define.h
```

Con `0` (por defecto) no se configura ningún pin: el panel no está cableado, los botones
siguen existiendo para la web y `panelLeds()` queda inactivo (no hay LEDs que mover).

Este bus es **independiente** del de relés (`relays595` usa 14/15/19/21): no se comparte ni
CLOCK ni LATCH, así que leer los botones no mueve los registros de los relés.

## 🔌 Pines de esta placa

| Señal | GPIO | Define |
|---|---|---|
| `CLOCK_PANEL` (SRCLK de los 595, CLK de los 165) | 27 | `SB_PANEL_PIN_CLOCK` |
| `LATCH_PANEL` (RCLK de los 595, /PL de los 165) | 26 | `SB_PANEL_PIN_LOAD` |
| `PANEL_DATA_16S_SERIAL` (Q7 de USW2) | 33 | `SB_PANEL_PIN_DATA_165` |
| `PANEL_DATA_595` (SER de ULEDS1) | 25 | `SB_PANEL_PIN_DATA_595` |

Cadena 165: `USW1.Q7 → USW2.DS`; `SER` de USW1 a GND; `/CE` de los dos a GND.
Cadena 595: `ULEDS1.QH' → ULEDS2.SER`; `/SRCLR` a 3V3; `/OE` atado en la placa.

## 💡 LEDs del panel (cadena 595)

`ShiftLedsClass` (`shiftleds.h`) controla los LEDs colgados de la cadena 595:

- El LED `n` cuelga del bit que dice `SB_PANEL_LED_BITS` (`custom/shiftbus_define.h`),
  no del bit `n-1`: en la placa los LEDs no van en orden.
  `ULEDS1` → QA=LED13, QB=LED8, QC=LED2, QD=LED7, QE=LED3, QF=LED9, QG=LED1;
  `ULEDS2` → QA=LED4, QB=LED6, QC=LED12, QD=LED11, QE=LED5, QF=LED10.
  El bit 0 es QA del 595 más cercano al ESP32 (`ULEDS1`).
- LEDs 1..12 = estado del botón/relé `n`; LED 13 = estado del WiFi (`SB_PANEL_LED_WIFI`).
- `set()` / `setAll()` / `setWord()` reescriben la cadena completa.
- `setOverride()` fuerza todas las salidas sin tocar el estado lógico (tests).
- Los LEDs siguen siempre a los relés: `shiftbusSyncPlugsWithRelays()` vuelca la palabra de
  relés a los botones y a los LEDs en cada lectura del bus.
- Descarga OTA (`custom/shiftbus_define.h`): mientras dura, el timer del bus **no lee los
  165** (con la flash ocupada dan pulsaciones fantasma que conmutan relés) ni reescribe los
  LEDs.
  - `shiftbusOtaDownloadStart()` se llama **antes de conectar**: cubre también el borrado de
    la partición OTA, que tarda segundos.
  - `shiftbusOtaDownloadEnd()` cuando termina sin reiniciar (error).
  - `shiftbusPanelLedsBlink(on)` hace parpadear los LEDs 1..12 del panel escribiendo la
    cadena en el acto.
  - `shiftbusOtaDownloadActive()` es lo que consulta el timer; si la descarga se queda sin
    avanzar `SB_OTA_DOWNLOAD_TIMEOUT_MS` se da por terminada igualmente y los LEDs vuelven
    solos al estado de los relés.

```c
panelLeds().set(3, true);                              // LED del botón 3 encendido
panelLeds().set(SB_PANEL_LED_WIFI, true);              // WiFi conectado
panelLeds().setAll(false);
```

## ⚡ 3,3 V

La placa del panel va a 3,3 V (no 5 V): `Vih` de los 74HC es `0,7·VDD = 2,31 V` y el ESP32
entrega ~3,2 V, así que no hace falta adaptación de nivel. Recalcula las resistencias serie
de los LEDs del panel y los pull-down de los botones para 3,3 V.

## 🚀 Uso

```cpp
shiftbusSetup();                       // configura el bus (si está activo) y registra botones
initShiftBusTimer();                   // lectura cada SHIFTBUS_READ_INTERVAL_MS

ShiftBusClass& panel = shiftbusPanel();
panel.setOutputWord(0, 0x0F);          // cadena 0 = LEDs (crudo, sin estado lógico)
panel.allOff(0);
bool c = panel.getInput(0, 2);         // chip 0, entrada C
ShiftButtonClass* b = panel.getButton(0);

panelLeds().set(1, true);              // LED 1 = botón/relé 1
panelLeds().set(SB_PANEL_LED_WIFI, true);
```

Las pulsaciones ejecutan `custom/shiftbus_actions.cpp`, donde la pulsación corta conmuta el
estado lógico del botón y actualiza el relé `n` (módulo `relays595`, bus propio) y el LED `n`.
