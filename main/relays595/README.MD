# Relés con chips 74HC595 (ESP-IDF)

Driver de salidas con 1 o varios **74HC595** encadenados (serie → paralelo). No incluye
lógica de relés ni reglas: solo configura los pines, mantiene el buffer de salidas y lo
envía a la cadena.

Para adaptarlo a otro proyecto **solo hay que tocar `custom/`**.

```
relays595/
├── relays595.h / relays595.cpp            # Relays595Class - escritura de la cadena de chips
└── custom/
    ├── config.h                           # Ajustes del módulo (chips máximos, retardo de reloj)
    └── relays595_define.h / .cpp          # Conexionado de los chips del proyecto
```

## 🔌 Conexionado

`Relays595Config` (en `custom/relays595_define.h`):

| Campo | Significado |
|---|---|
| `chipCount` | Nº de chips 595 (1..`SHIFT595_MAX_CHIPS`) |
| `pinLatch` | RCLK (carga de las salidas) |
| `pinClock` | SRCLK |
| `pinData` | SER del **primer** chip de la cadena |
| `pinEnable` | `/OE` de las salidas, activo a nivel bajo |

**Cadena:** `QH'` (pin 9) del primer chip → `SER` (pin 14) del siguiente. El primer byte
que se envía acaba en el chip más lejano, por eso `write()` empieza por el último chip.
`/SRCLR` (pin 10) de todos los chips a 3V3.

**Numeración:** `chip 0` es el primero de la cadena (el que recibe `pinData`) y `bit 0` es
la salida **QA** de cada chip (`bit 7` = **QH**).

## 🚀 Uso

```cpp
#include "relays595/relays595.h"

Relays595.setup();                  // configura pines y deja todas las salidas a 0
Relays595.setWord(0b000000000101);  // RELAY1 y RELAY3 ON, el resto OFF
Relays595.setRelay(12, true);       // RELAY12 ON
Relays595.setBit(0, 0, true);       // chip 0, QA -> ON
Relays595.setByte(0, 0xFF);         // chip 0 completo
Relays595.allOff();                 // todas las salidas a 0
Relays595.setEnabled(false);        // salidas en alta impedancia (/OE alto)
Relays595.setInhibited(true);       // la cadena recibe 0 aunque el estado lógico diga otra cosa
```

`setInhibited(true)` deja el estado lógico intacto (`getWord()` sigue devolviendo lo mismo)
pero envía todo a 0: sirve para el widget de pruebas (`CFG_INHIBITE_RELAYS`) y para la
descarga OTA, que apaga los relés y los mantiene inhibidos hasta el reinicio.

`setWord()` es la forma rápida: un `uint16_t` con **bit 0 = RELAY1**, bit 1 = RELAY2,
… bit 11 = RELAY12. Los bits 12–15 no se usan. `getWord()` devuelve el último valor escrito.

`setBit()` / `setByte()` / `allOff()` actualizan el buffer y envían la cadena completa
(latch incluido). `getBit()` / `getByte()` devuelven el último valor escrito.

## 🔌 Bus independiente del panel

Este driver es dueño exclusivo de `LATCH`, `CLOCK`, `DATA` y `/OE` de los relés. El panel
(165 + 595 de LEDs) va en el módulo `shiftbus_165_595`, con otro CLOCK y otro LATCH, así que:

- Leer los botones **no** mueve los registros de los relés: no hay que reenviar nada.
- Escribir un relé **no** toca los LEDs del panel.
- Cada driver puede vivir en su propia tarea sin atención al otro (el de relés está
  protegido con un mutex porque lo usan la web y el timer de botones).

Si en el futuro compartes CLOCK/LATCH entre las dos placas, tendrás que unificar los dos
drivers en uno solo (dos cadenas con `DATA` independiente): cada latch debe llevar datos
válidos para todas las cadenas a la vez.

## 📋 Mapa de este proyecto (2 × 74HC595, 12 relés)

`LATCH = GPIO23` · `CLOCK = GPIO22` · `DATA = GPIO21` · `OE = GPIO19` ·
`URELAYS1.QH' → URELAYS2.SER` · `URELAYS2.QH'` sin conectar · alimentación 3V3

| Relé | Chip | Bit (salida) | | Relé | Chip | Bit (salida) |
|---|---|---|---|---|---|---|
| RELAY1 | 0 | 1 (QB) | | RELAY7 | 0 | 7 (QH) |
| RELAY2 | 0 | 2 (QC) | | RELAY8 | 0 | 0 (QA) |
| RELAY3 | 0 | 3 (QD) | | RELAY9 | 1 | 1 (QB) |
| RELAY4 | 0 | 4 (QE) | | RELAY10 | 1 | 2 (QC) |
| RELAY5 | 0 | 5 (QF) | | RELAY11 | 1 | 3 (QD) |
| RELAY6 | 0 | 6 (QG) | | RELAY12 | 1 | 4 (QE) |

Nivel alto = relé activado (cada `RELAYx` ataca la base de un NPN BC849).

## ⚡ Notas eléctricas

- Todo el bus (ESP32 y 74HC595) funciona a **3,3 V**: `Vih` del HC595 es `0,7·VDD = 2,31 V`
  y el GPIO saca ~3,2 V, así que no hace falta adaptador de nivel.
- El `/OE` solo existe en esta placa. Durante el reset el GPIO21 queda como entrada flotante
  y `/OE` es activo a nivel bajo → **pull-up externo de 10k a 3V3** para que los relés
  arranquen deshabilitados. Un pull-down de 10k en `RCLK`/`SRCLK` evita flancos parásitos.
- A 3,3 V cada salida del 595 entrega ~4 mA: revisa la resistencia de base del BC849.
