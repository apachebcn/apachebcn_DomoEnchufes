
README - Funciones y elementos del template HTML del termostato (header/html_template.cpp)

Resumen
-------
Este archivo genera la porción superior (header) del panel web del termostato diferencial WiFi.
Contiene:
 - Metadatos HTML y estilos CSS usados por la aplicación web.
 - Un conjunto de utilidades JavaScript que controlan:
     * la interacción con el servidor (fetch),
     * indicadores de carga (overlay "loading"),
     * generación dinámica de controles en formularios,
     * manejo de mensajes flash y navegación.
 - Enlaces de navegación principales y elementos visuales reutilizables (LEDs, switches).

Placeholders en el template
---------------------------
El HTML está pensado para ser rellenado con valores dinámicos:
 - %TITLE%                -> título de la página (meta title).
 - %DisplayFlashMsgOk%    -> "display" CSS para el mensaje flash de éxito ("block" o "none").
 - %FlashMsgOk%           -> texto del mensaje de éxito.
 - %DisplayFlashMsgError% -> "display" CSS para el mensaje flash de error.
 - %FlashMsgError%        -> texto del mensaje de error.

Estructura básica del DOM
-------------------------
- <header id='header-head-title'>   : cabecera principal con h1#head-title.
- <div id="loading">                : overlay de carga con .spinner; mostrado/oculto por funciones lo_on/lo_off.
- Mensajes flash:
    - #flash-success (clase: flash-message success)
    - #flash-message.error   (clase: flash-message error)
- Conjunto de enlaces de navegación con clase "SL" (Server-Load) y botones para diferentes secciones.

Estilos clave
-------------
- .switch, .slider, .slider-green, .slider-red, .slider-violet : estilos para interruptores tipo "toggle".
- .flash-message, .flash-message-ok, .flash-message-err : mensajes de feedback.
- #loading y .spinner : overlay y animación para indicar operaciones en curso.

JavaScript - Funciones públicas y su comportamiento
---------------------------------------------------

**logout()**
 - Propósito: Cerrar la sesión estándar (login por cookie).
 - Comportamiento:
     1. Redirige a "/logout" (GET).
     2. El servidor destruye la sesión en RAM, borra la cookie (Max-Age=0) y redirige a /login.
 - Notas: el login por cookie reemplazó al antiguo HTTP Basic Auth (ya no hay credenciales
   cacheadas por el navegador que "olvidar"). Ver main/http_server/html_pages/login/ y
   main/webserver/webserver_session.*

**r(url, withTimeStamp=false, alertResponse=false)**
 - Propósito: Realizar petición GET a 'url' con control del overlay de carga y manejo básico de errores.
 - Parámetros:
     - url (string): URL a solicitar.
     - withTimeStamp (bool): si true añade '?_=<timestamp>' para evitar cache.
     - alertResponse (bool): si true muestra un alert() con la respuesta textual.
 - Comportamiento:
     1. Si withTimeStamp, anexa un parámetro _ con el timestamp actual.
     2. Llama lo_on() para mostrar el overlay.
     3. Usa fetch() y:
         - Si response.ok === false lanza error y oculta overlay.
         - Si ok, obtiene texto, oculta overlay y opcionalmente alerta la respuesta.
 - Errores: registra en consola en caso de fallo y oculta el overlay.

**alertSendedCommand()**
 - Propósito: mostrar un alert indicando que una orden fue enviada.
 - Comportamiento: simplemente hace alert("Se va ha enviar la orden al termostato").

**goe(n)**
document.getElementById(n).

**lo_get()**
devuelve goe('loading') (elemento overlay).

**lo_on() / lo_off()**
 - lo_on(): muestra el overlay #loading (style.display="block") si existe.
 - lo_off(): oculta el overlay (style.display="none") si existe.
 - Uso: proteger/indicar operaciones asíncronas de larga duración.

**sb(bi)**
 - Resaltar botón conforme está selecionado.
 Lo pinta de azul y negrita.

**cr_t(cn, cv, cls, wtd)**
 - Propósito: genera un string HTML con un input (nombre y valor), con clase y opcionalmente envuelto en <td>.
 - Parámetros:
     - cn (string): nombre (name) del input.
     - cv (string): valor (value) del input.
     - cls (string): clase CSS para el input.
     - wtd (int): 0 = sin <td>, 1 = <td>, 2 = <td class='tdc'>.
 - Nota: devuelve el HTML como string (ya NO usa document.write). El render final de cada página
   lo vuelca en #page-root con renderPageContent() (innerHTML), sin document.write.

**cr_t80 / cr_t200 / cr_t500**
 - Wrappers para cr_t con clases predefinidas "text80", "text200", "text500".
 - Firma: cr_t80(cn,cv,wtd) etc.

**cr_bs1(cn, cv, wtd)**
 - Propósito: crear un **switch** binario (checkbox) con valor escondido y control visual.
 - Incluye un hidden para aportar el valor "0"

**cr_bs2(cn, cv)**
 - Propósito: lógica para controles ternarios (OFF/ON) que usan dos checkboxes visuales.
 Inserta 2 tds con dos cr_bs1, uno para ON y otro para OFF

**cr_bs2_click(cn, from)**
 - Función que usa cr_bs2

cr_bt_s()
 - Submit con; <input class="SL btn-action" ... value="GUARDAR">

Mecanismo de enlaces "SL" (server-load)
---------------------------------------
Todos los:
- a
- form
- button

Activan el "Loading" al ser clicados o actuados.
Entonces, si ponemos `<a class='SL' href=''>x</a>`, el elemento activará la capa Loading al recibir el click.
(Hay que asegurarse que el mecanismo que active haga el loading-off `lo_off`)


