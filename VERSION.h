/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-04
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"
#include <string>

#pragma once


// formato de versión
// DIA.MES.AÑO (BUILD) IDF
// IMPORTANTE NO OLVIDAR TERMINAR EL STRING DE LA VERSIÓN CON IDF
//
// primer digito, DÍA
// segundo digito, MES
// tercer digito, AÑO
// puedo adjuntar un (build x) si hago varias compilaciones en un mismo día

#define VERSION_BASENAME "22.12.2026"

// Versión final del firmware.
#define VERSION VERSION_BASENAME


/*
URL de un asset del VPS con cache-busting por versión de firmware.
  VPS_CSS("/base.css") -> "http://.../assets/css/base.css?v=11.11.2026"
  VPS_JS("/base.js")   -> "http://.../assets/js/base.js?v=11.11.2026"
  VPS_ASSETS("/images/logo.webp") -> "http://.../assets/images/logo.webp?v=..."

Al cambiar VERSION cada compilación genera URLs nuevas, de forma que los
navegadores no reutilizan el css/js que cachearon con versiones anteriores
(aunque ese caché tenga un max-age muy alto). El nombre debe ser seguro en una
URL (sin espacios, '&' ni '?').
*/
/*
El servidor base se resuelve en tiempo de ejecución con la variable configurable
CFG_VPS_SERVER_ASSETS usando el token %C_184% (mismo mecanismo de sustitución de
variables C_* que ya aplica el webserver a las plantillas). Así no hace falta
ningún cambio en webserver.cpp. Las páginas con render propio (login) sustituyen
el token con vpsAssetsServerUrl().
*/
#define VPS_ASSETS(path) "%C_184%" path "?v=" VERSION
#define VPS_CSS(path)    VPS_ASSETS("/css" path)
#define VPS_JS(path)     VPS_ASSETS("/js" path)

// URL base de assets resuelta en tiempo de ejecución: lee la variable
// configurable CFG_VPS_SERVER_ASSETS; si está vacía usa VPS_SERVER_ASSETS_DEFAULT.
std::string vpsAssetsServerUrl();


// Versión final del firmware (ya compuesta en precompilación, sin runtime).
inline std::string versionGetDisplay()
{
    return VERSION;
}
