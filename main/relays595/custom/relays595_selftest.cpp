/**
 * @author      Pedro Reina Rojas
 * @email      apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 *
 * Autotest de la cadena de 595: alterna 0x55 (QA,QC,QE,QG a 3V3) y
 * 0xAA (QB,QD,QF,QH a 3V3) en los dos chips, para comprobar cableado.
 */
#include "CONFIG.h"

#include <cstdio>

#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

#include "../relays595.h"
#include "./relays595_define.h"
#include "./relays595_selftest.h"


void relays595SelfTest()
{
    printf("\n\r");
    printf("==================================================\n\r");
    printf(" TEST 595: patrones intercalados 0x55 / 0xAA\n\r");
    printf(" LATCH=%d CLOCK=%d DATA=%d OE=%d\n\r",
           RL595_PIN_LATCH, RL595_PIN_CLOCK, RL595_PIN_DATA, RL595_PIN_ENABLE);
    printf(" 0x55 en ambos chips -> QA,QC,QE,QG a 3V3\n\r");
    printf(" 0xAA en ambos chips -> QB,QD,QF,QH a 3V3\n\r");
    printf(" 0xFF / 0x00 -> sólo las 8 salidas de URELAYS1\n\r");
    printf(" 0x00 / 0xFF -> sólo las 8 salidas de URELAYS2\n\r");
    printf("==================================================\n\r\n\r");

    // Patrones de salidas físicas del chip: se usa setByte() porque setWord()
    // trabaja con relés lógicos y su mapa puede no coincidir con QA..QH.
    while (true)
    {
        printf("TEST 595 -> 0x55 / 0x55 (QA,QC,QE,QG de los DOS chips)\n\r");
        Relays595.setByte(0, 0x55);
        Relays595.setByte(1, 0x55);
        vTaskDelay(pdMS_TO_TICKS(RL595_SELFTEST_PERIOD_MS));

        printf("TEST 595 -> 0xAA / 0xAA (QB,QD,QF,QH de los DOS chips)\n\r");
        Relays595.setByte(0, 0xAA);
        Relays595.setByte(1, 0xAA);
        vTaskDelay(pdMS_TO_TICKS(RL595_SELFTEST_PERIOD_MS));

        printf("TEST 595 -> 0xFF / 0x00 (sólo las 8 salidas de URELAYS1)\n\r");
        Relays595.setByte(0, 0xFF);
        Relays595.setByte(1, 0x00);
        vTaskDelay(pdMS_TO_TICKS(RL595_SELFTEST_PERIOD_MS));

        printf("TEST 595 -> 0x00 / 0xFF (sólo las 8 salidas de URELAYS2)\n\r");
        Relays595.setByte(0, 0x00);
        Relays595.setByte(1, 0xFF);
        vTaskDelay(pdMS_TO_TICKS(RL595_SELFTEST_PERIOD_MS));
    }
}


void relays595TestWalk(uint16_t stepMs)
{
    const uint16_t stepOffMs = (stepMs / 4 > 0) ? (uint16_t)(stepMs / 4) : 1;

    printf("\n\r==================================================================\n\r");
    printf(" TEST RELAYS: RELAY1..RELAY%d, %d ms por salida\n\r", RL595_RELAY_COUNT, stepMs);
    printf(" LATCH=%d CLOCK=%d DATA=%d OE=%d\n\r",
           RL595_PIN_LATCH, RL595_PIN_CLOCK, RL595_PIN_DATA, RL595_PIN_ENABLE);
    printf("==================================================================\n\r");

    Relays595.allOff();
    vTaskDelay(pdMS_TO_TICKS(stepMs));

    for (uint8_t relay = 1; relay <= RL595_RELAY_COUNT; ++relay)
    {
        Relays595.setRelay(relay, true);
        printf("TEST RELAYS -> RELAY%d ON  (word=0x%04X)\n\r", relay, Relays595.getWord());
        vTaskDelay(pdMS_TO_TICKS(stepMs));

        Relays595.setRelay(relay, false);
        printf("TEST RELAYS -> RELAY%d OFF (word=0x%04X)\n\r", relay, Relays595.getWord());
        vTaskDelay(pdMS_TO_TICKS(stepOffMs));
    }

    Relays595.setWord(0x0FFF);
    printf("TEST RELAYS -> todos ON  (word=0x%04X)\n\r", Relays595.getWord());
    vTaskDelay(pdMS_TO_TICKS(stepMs * 2));

    Relays595.allOff();
    printf("TEST RELAYS -> todos OFF (word=0x%04X)\n\r", Relays595.getWord());
}
