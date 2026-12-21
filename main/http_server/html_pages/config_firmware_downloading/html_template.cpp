/**
 * @file        main.cpp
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


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "html_template.h"

const char* html_template__config_firmware_downloading = R"=====(<script>sb("btn_config_firmware");</script>
<span class='dlw-title'>Ahora mismo el software se está descargando.</span><br>
<span class='dlw-warn'>En la placa del termostato podrás ver todos los leds en intermitencia durante el proceso de descarga.</span><br>
<br>
Si la conexión wifi no es muy lenta, este proceso no tomará ni un minuto.<br>
<br>
Espera un par de minutos y vuelve a acceder al termostato<br>
<br>
Después de descargar el software el termostato se reiniciará, aplicando todos los cambios de la nueva versión.<br>
Si vuelves a la pestaña 'Home' podrás ver la versión actual, que debe ser igual a la que dice el servidor OTA.<br>
<br>
Debes tener en cuenta en las notas de la versión, si menciona reiniciar la configuración de la memoria Eprom.<br>
Esto puede suceder porque se ha cambiado la estructura del mismo, y tus datos almacenados pueden ser mal intepretados en la lectura de la configuración<br>
Y puede suceder como se dice en España, "que la lies parda".<br>
<br>
Si necesitas reinicar la configuración, por este o cualquier otro motivo, puedes hacerlo desde la placa del termostato en el switch puenteable "erase Eprom", o desde la pestaña 'Firmware' el botón "reiniciar configuración".<br>
<br>
<a href='/'>Volver al home</a>)=====";

#endif
