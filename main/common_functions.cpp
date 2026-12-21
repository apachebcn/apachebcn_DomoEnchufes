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


#include <string>
#include <cstdarg>
#include <cstring>
#include <cmath>
#include <cctype>
#include <stdio.h>
#include <algorithm>

#include "print_uart/print_uart.h"
#include "common_functions.h"
#include "config_var/config_var.h"
#include "esp_system.h"
#include "tasks/tasks.h"


void printTask(TaskHandle_t task, UBaseType_t stack_size_words)
{
    if (task == NULL)
    {
        printUart("_EEE TASK: handle NULL, no se puede analizar");
        return;
    }

    const size_t STACK_LOW_THRESHOLD     = 512;        // bytes
    const size_t STACK_EXCESS_THRESHOLD = 2048;       // bytes
    const size_t HEAP_THRESHOLD          = 32 * 1024;  // 32 KB
    const size_t DRAM_THRESHOLD          = 16 * 1024;  // 16 KB
    const size_t DRAM_EXCESS_THRESHOLD   = 64 * 1024;  // 64 KB
    const size_t IRAM_THRESHOLD          = 8 * 1024;   // 8 KB
    const size_t DMA_THRESHOLD           = 8 * 1024;   // 8 KB
    const size_t STACK_MARGIN_BYTES      = 512;        // margen de seguridad

    UBaseType_t pila_libre_words = uxTaskGetStackHighWaterMark(task);
    size_t stack_bytes_libres = pila_libre_words * sizeof(StackType_t);
    size_t stack_bytes_totales = stack_size_words * sizeof(StackType_t);
    size_t stack_bytes_usados = stack_bytes_totales - stack_bytes_libres;

    size_t stack_recomendado_bytes = stack_bytes_usados + STACK_MARGIN_BYTES;
    size_t stack_recomendado_words = (stack_recomendado_bytes + 3) / 4; // redondeo

    size_t heap_actual = esp_get_free_heap_size();
    size_t heap_minimo = esp_get_minimum_free_heap_size();
    size_t heap_dram   = heap_caps_get_free_size(MALLOC_CAP_8BIT);   // DRAM pura
    size_t heap_iram   = heap_caps_get_free_size(MALLOC_CAP_EXEC);
    size_t heap_dma    = heap_caps_get_free_size(MALLOC_CAP_DMA);

    printUart("_III TASK %s:", pcTaskGetName(task));

    // 🔍 Stack
    if (stack_bytes_libres < STACK_LOW_THRESHOLD)
    {
        printUart("_EEE ⚠️ Stack libre bajo: %d bytes", stack_bytes_libres);
        printUart("_WWW 🛠️ Sugerencia: aumenta stack_size a ~%d (palabras)", stack_recomendado_words);
    }
    else if (stack_bytes_libres > STACK_EXCESS_THRESHOLD)
    {
        printUart("_WWW 🟡 Stack sobredimensionado: %d bytes libres", stack_bytes_libres);
        printUart("_WWW 🛠️ Sugerencia: puedes bajar stack_size a ~%d (palabras)", stack_recomendado_words);
    }
    else
    {
        printUart("✅ Stack ajustado: %d bytes libres", stack_bytes_libres);
    }

    // 📌 Chuleta para xTaskCreatePinnedToCore
    printUart("📌 Consejo: usa stack_size = %d (palabras) → equivale a ~%d bytes", stack_recomendado_words, stack_recomendado_words * 4);

    // 🔍 Heap
    if (heap_actual < HEAP_THRESHOLD)
        printUart("_EEE ⚠️ Heap libre bajo: %d bytes", heap_actual);
    else
        printUart("✅ Heap libre OK: %d bytes", heap_actual);

    if (heap_minimo < HEAP_THRESHOLD)
        printUart("_EEE ⚠️ Heap mínimo histórico bajo: %d bytes", heap_minimo);
    else
        printUart("✅ Heap mínimo OK: %d bytes", heap_minimo);

    // 🔍 DRAM
    if (heap_dram < DRAM_THRESHOLD)
        printUart("_EEE ⚠️ DRAM libre baja: %d bytes", heap_dram);
    else if (heap_dram > DRAM_EXCESS_THRESHOLD)
        printUart("_WWW 🟡 DRAM libre ahora mismo: %d bytes libres", heap_dram);
    else
        printUart("✅ DRAM ajustada: %d bytes libres", heap_dram);

    // 🔍 IRAM
    if (heap_iram < IRAM_THRESHOLD)
        printUart("_EEE ⚠️ IRAM libre baja: %d bytes", heap_iram);
    else
        printUart("✅ IRAM libre OK: %d bytes", heap_iram);

    // 🔍 DMA
    if (heap_dma < DMA_THRESHOLD)
        printUart("_EEE ⚠️ DMA libre baja: %d bytes", heap_dma);
    else
        printUart("✅ DMA libre OK: %d bytes", heap_dma);
    printUart("\n");
}


void printTasks()
{
    printTask(handleTaskSerialInputCommand, TASK_SERIAL_INPUT_COMMAND_SIZE);
    #if CONFIG_COMPILE_WITH_NETWORK
        printTask(handleTaskLazyActions, TASK_LAZY_ACTIONS_SIZE);
    #endif
}


void trim(std::string& s)
{
    // conjunto de espacios ASCII
    const char* ws = " \t\n\r\f\v";

    // índice del primer no-espacio
    const std::size_t start = s.find_first_not_of(ws);
    if (start == std::string::npos)
    {
        s.clear(); // todo eran espacios
        return;
    }

    // índice del último no-espacio
    const std::size_t end = s.find_last_not_of(ws);

    // recortar in-place
    s.erase(end + 1);        // recorta cola
    s.erase(0, start);       // recorta cabeza
}


bool isSafeString(const char* ptr)
{
    // Verifica que el puntero no sea nulo
    if (!ptr) return false;

    // Verifica que apunte a DRAM interna (no flash, no MMU, no basura)
    if (!esp_ptr_internal(ptr)) return false;

    // Verifica que tenga terminador y no sea absurdamente larga
    size_t maxLen = 128;
    for (size_t i = 0; i < maxLen; ++i)
    {
        if (ptr[i] == '\0') return true;
    }

    // Si no encontramos terminador en 128 bytes, lo consideramos corrupto
    return false;
}


std::string replaceChar(const std::string& input, char toReplace, const std::string& replacement)
{
    // Calcula cuántos caracteres se van a reemplazar
    size_t count = std::count(input.begin(), input.end(), toReplace);

    // Reserva memoria suficiente para el resultado final
    std::string result;
    result.reserve(input.size() + count * (replacement.size() - 1));

    // Construye la cadena reemplazando
    for (char c : input)
    {
        if (c == toReplace)
            result += replacement;
        else
            result.push_back(c);
    }

    return result;
}


bool isNumeric(const std::string& value)
{
    if (value.empty())
    {
        return false; // cadena vacía no es un número
    }

    size_t start = 0;
    if (value[0] == '-') // permite signo negativo
    {
        if (value.length() == 1)
        {
            return false; // solo "-" no es válido
        }
        start = 1;
    }

    bool hasDecimal = false;

    for (size_t i = start; i < value.length(); ++i)
    {
        unsigned char c = static_cast<unsigned char>(value[i]);

        if (std::isdigit(c))
        {
            continue;
        }
        else if (c == '.' && !hasDecimal)
        {
            hasDecimal = true; // primer punto decimal permitido
        }
        else
        {
            return false; // cualquier otro carácter invalida
        }
    }

    return true;
}


#if CONFIG_COMPILE_WITH_NETWORK == 1

    std::string urlDecode(const std::string &src)
    {
        std::string ret;
        char ch;
        int i, ii;
        for (i = 0; i < src.length(); i++)
        {
            if (src[i] == '%' && i + 2 < src.length() &&
                std::isxdigit(src[i+1]) && std::isxdigit(src[i+2]))
                {
                sscanf(src.substr(i+1, 2).c_str(), "%x", &ii);
                ch = static_cast<char>(ii);
                ret += ch;
                i += 2;
            }
            else if (src[i] == '+')
            {
                ret += ' ';  // '+' en URL encode es espacio
            }
            else
            {
                ret += src[i];
            }
        }
        return ret;
    }


    std::string urlEncode(const std::string &src)
    {
        static const char hex[] = "0123456789ABCDEF";
        std::string ret;
        ret.reserve(src.size() * 3);
        for (unsigned char c : src)
        {
            if (std::isalnum(c) || c == '-' || c == '_' || c == '.' || c == '~')
            {
                ret += static_cast<char>(c);
            }
            else
            {
                ret += '%';
                ret += hex[(c >> 4) & 0x0F];
                ret += hex[c & 0x0F];
            }
        }
        return ret;
    }


    void urlFilter(std::string& url)
    {
        trim(url);
        if (!url.empty() && url.back() == '/')
        {
            url.pop_back();
        }
    }


#endif
