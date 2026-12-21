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
#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1


// Tamaño máximo del buffer de envío (URL + parámetros) y también de la
// respuesta recibida (se reutiliza el mismo buffer).
// Ajustado a 6000: el peor caso calculado (PRO, 14 nombres de 30 chars 100%
// URL-encoded + 28 reglas x 10 condiciones) ocupa ~5344 bytes.
#define HTTP_CLIENT_MAX_SEND 6000

// Tamaño del buffer interno TX de esp_http_client (construye la línea de
// petición: método + ruta + query). Debe cubrir al menos la URL (~5344 B en el
// peor caso PRO), por lo que se usa el mismo valor 6000.
#define HTTP_BUFFER_SIZE_RX 2000
#define HTTP_BUFFER_SIZE_TX 6000

#endif // CONFIG_COMPILE_WITH_NETWORK
