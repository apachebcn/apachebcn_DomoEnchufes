Estos ficheros solamente es una copia original de lo que hay que subir al servidor vps para que sirva los ficheros al esp32.
l navegador se sirve de estos ficheros desde el servidor vps, no desde el esp32 (para no usar cpu y ram del esp32), y los ficheros scripts se encargan de recoger los valores del esp32 vía api.
Dentro de /assets/: css/ (hojas de estilo), js/ (scripts) e images/ (imágenes).
La dirección base es el define VPS_SERVER_ASSETS de CONFIG.h (indicado en config.h).
