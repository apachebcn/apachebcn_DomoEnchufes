idf_component_register(

    SRCS

    "main.cpp"
    "cJSON/cJSON.c"

    "common_functions.cpp"
    "print_uart/print_uart.cpp"

    "tasks/tasks.cpp"
    "tasks/task_serial_input.cpp"
    "tasks/task_lazy_actions.cpp"
    "tasks/task_wifi_alive.cpp"

    "relays595/relays595.cpp"
    "relays595/custom/relays595_define.cpp"
    "relays595/custom/relays595_selftest.cpp"

    "shiftbus_165_595/shiftbus.cpp"
    "shiftbus_165_595/shiftleds.cpp"
    "shiftbus_165_595/shiftbutton.cpp"
    "shiftbus_165_595/shiftbus_timer.cpp"
    "shiftbus_165_595/custom/shiftbus_define.cpp"
    "shiftbus_165_595/custom/shiftbus_actions.cpp"

    "status_leds/status_leds.cpp"
    "status_leds/custom/status_leds_define.cpp"
    "status_leds/custom/status_leds_selftest.cpp"

    "beeper/beeper.cpp"
    "beeper/custom/beeper_define.cpp"

    "wifi/wifi.cpp"
    "wifi/custom/wifi_config_vars.cpp"
    "wifi/custom/wifi_events.cpp"
    "http_client/http_client.cpp"

    "ntp/ntp.cpp"

    "webserver/webserver.cpp"
    "webserver/webserver_session.cpp"
    "webserver/custom/webserver_register_uri.cpp"

    "eprom/eprom.cpp"

    "config_var/config_var.cpp"
    "config_var/custom/config_var_define.cpp"

    "helpers.cpp"

    "serial_input_command/serial_input_command.cpp"
    "serial_input_command/custom/serial_input_command_define_help.cpp"
    "serial_input_command/custom/serial_input_command_define_commands.cpp"
    "serial_input_command/custom/serial_input_command_define_commands_functions.cpp"

    "ota_update/ota_update.cpp"
    "ota_update/custom/ota_update_define.cpp"

    "http_server/html_pages/header/html_template.cpp"
    "http_server/buttons_view.cpp"
    "http_server/hardware_view.cpp"
    "http_server/html_pages/home/html_page.cpp"
    "http_server/html_pages/home/html_template.cpp"
    "http_server/html_pages/config_buttons/html_page.cpp"
    "http_server/html_pages/config_buttons/html_template.cpp"

    "http_server/html_pages/config_network/html_page.cpp" "http_server/html_pages/config_network/html_template.cpp"
    "http_server/html_pages/config_info/html_page.cpp" "http_server/html_pages/config_info/html_template.cpp"
    "http_server/html_pages/config_security/html_page.cpp" "http_server/html_pages/config_security/html_template.cpp"
    "http_server/html_pages/config_test/html_page.cpp" "http_server/html_pages/config_test/html_template.cpp"
    "http_server/html_pages/config_test_main/html_page.cpp" "http_server/html_pages/config_test_main/html_template.cpp"
    "http_server/html_pages/config_test_interface/html_page.cpp" "http_server/html_pages/config_test_interface/html_template.cpp"
    "http_server/html_pages/config_debug/html_page.cpp" "http_server/html_pages/config_debug/html_template.cpp"
    "http_server/html_pages/config_firmware/html_page.cpp" "http_server/html_pages/config_firmware/html_template.cpp"
    "http_server/html_pages/config_firmware_downloading/html_page.cpp" "http_server/html_pages/config_firmware_downloading/html_template.cpp"
    "http_server/html_pages/login/html_page.cpp" "http_server/html_pages/login/html_template.cpp"

    "http_server/webserver_api/html_page.cpp"
    "http_server/webserver_api/webserver_api.cpp"
    "http_server/api/api.cpp"

    # CONFIG.h y VERSION.h viven en la raíz del proyecto (movidos fuera de main/).
    INCLUDE_DIRS "." "cJSON" "${PROJECT_DIR}"

    REQUIRES
        esp_system
        esp_wifi
        esp_netif
        lwip
        esp_http_server
        esp_https_ota
        esp_timer
        esp_hw_support
        nvs_flash
        mbedtls
        esp_driver_gpio
        esp_driver_ledc
        esp_driver_uart

    PRIV_REQUIRES
        app_update

)

cmake_minimum_required(VERSION 3.16)   # Exige que CMake sea al menos la versión 3.16 (la mínima que pide ESP-IDF 5.5)

set(CMAKE_CXX_STANDARD 17)             # Define que el proyecto se compile con el estándar C++17
set(CMAKE_CXX_STANDARD_REQUIRED ON)    # Obliga a que sea C++17, no permite caer a versiones anteriores

execute_process(
    COMMAND ${CMAKE_C_COMPILER} -dumpversion
    OUTPUT_VARIABLE GCC_VERSION_RAW
    OUTPUT_STRIP_TRAILING_WHITESPACE
)
if(NOT GCC_VERSION_RAW STREQUAL "12.2.0")
    message(WARNING "Compilador distinto de 12.2.0: ${GCC_VERSION_RAW}")
    message(WARNING "Compilador distinto de 12.2.0: ${GCC_VERSION_RAW}")
    message(WARNING "Compilador distinto de 12.2.0: ${GCC_VERSION_RAW}")
    message(WARNING "Compilador distinto de 12.2.0: ${GCC_VERSION_RAW}")
    message(WARNING "Compilador distinto de 12.2.0: ${GCC_VERSION_RAW}")
endif()
