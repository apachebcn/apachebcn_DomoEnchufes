#define OTA_UPDATE_BUFFER_SIZE 2048

/*
URL base del servidor OTA.

Valor por defecto (compilado). En tiempo de ejecución se usa la variable
configurable CFG_OTA_URL (id 185, grupo Network); si está vacía se usa este
default. Sin '/' final (el path lo añade OTA_SERVER_PATH).
*/
#define OTA_SERVER_URL_DEFAULT "http://domoenchufes.pedroreinarojas.com"
#define OTA_FILENAME "Firmware.bin"
#define OTA_FILE_VERSION "Firmware.version.txt"
#define OTA_SERVER_PATH "ota"
