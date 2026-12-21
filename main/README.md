# Entorno de compilación

Este proyecto se compila con:

- Toolchain: **xtensa-esp-elf-15.2.0_20251204**
  - GCC versión: 15.2.0
  - Arquitectura: ESP32 clásico (Xtensa LX6)
  - Plataforma: Linux x86_64
  - Fecha de build del paquete: 2025-12-04

- ESP-IDF: v6.1-dev-1799-g35e0c8a343 (rama de desarrollo; última estable: v5.x)
- Python: 3.14.10
- CMake: >=3.22 (IDF 6.1 lo exige; instalado 4.5.1)
- Ninja: 1.12.1

Para incializar este proyecto, se ha de realizar la copia de los archivos de configuración por defecto:
 * - Se copia `sdkconfig.defaults` a `sdkconfig` para establecer la configuración base del SDK.
 * - Se copia `CONFIG.h.default` a `CONFIG.h` para definir los parámetros de configuración iniciales del proyecto.
 * - Inicializar idf.py menuconfig

 