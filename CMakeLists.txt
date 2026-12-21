# The following five lines of boilerplate have to be in your project's
# CMakeLists in this exact order for cmake to work correctly
cmake_minimum_required(VERSION 3.22)

# Forzar configuraciones personalizadas
set(SDKCONFIG_DEFAULTS "sdkconfig.defaults")

include($ENV{IDF_PATH}/tools/cmake/project.cmake)
project(domoenchufes)

# Post-build: además del binario por defecto, crear una copia con nombre
# `terminal-server.bin` para sistemas que esperan ese nombre.
# Adjuntar el paso al target `app` (target estándar generado por ESP-IDF)
add_custom_command(TARGET app POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${CMAKE_BINARY_DIR}/${PROJECT_NAME}.bin
        ${CMAKE_BINARY_DIR}/terminal-server.bin
)

# Validar versión mínima requerida de ESP-IDF (6.0+)
# Esta validación ocurre después de incluir el proyecto de ESP-IDF
message(STATUS "ESP-IDF version: ${IDF_VERSION}")
if(IDF_VERSION_MAJOR LESS 6)
    message(FATAL_ERROR 
        "\n========== ESP-IDF VERSION ERROR ==========\n"
        "This project requires ESP-IDF 6.0 or later.\n"
        "Current version: ${IDF_VERSION_MAJOR}.${IDF_VERSION_MINOR}.${IDF_VERSION_PATCH}\n"
        "\n"
        "You are using ESP-IDF 5.x which is no longer compatible.\n"
        "Please upgrade to ESP-IDF 6.1:\n"
        "  Visit: https://docs.espressif.com/projects/esp-idf/en/latest/esp32/get-started/index.html\n"
        "\nReason: ESP-IDF 6.0 refactored driver components (driver/gpio.h is now in esp_driver_gpio)\n"
        "========================================\n")
endif()

set(EXTRA_COMPONENT_DIRS components)
