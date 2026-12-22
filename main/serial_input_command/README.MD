# 📡 Módulo de Comandos de Entrada Serie - ESP32

Sistema modular de interpretación y ejecución de comandos recibidos por consola serie para ESP32 con ESP-IDF v5.5.1. Diseñado para facilitar la interacción textual con el firmware y permitir configuración y control remoto.

---

## 📖 Índice

- [🏗️ Arquitectura Modular](#️-arquitectura-modular)
- [🚀 Inicio Rápido](#-inicio-rápido)
- [📁 Estructura de Archivos](#-estructura-de-archivos)
- [🎯 Comandos Disponibles](#-comandos-disponibles)
- [💻 API Principal](#-api-principal)
- [🧪 Ejemplo de Uso Completo](#-ejemplo-de-uso-completo)
- [✨ Características Avanzadas](#-características-avanzadas)
- [🚀 Ventajas del Sistema Modular](#-ventajas-del-sistema-modular)
- [⚠️ Notas Críticas de Implementación](#️-notas-críticas-de-implementación)
- [📝 Historial de Desarrollo](#-historial-de-desarrollo)

---

## 🏗️ Arquitectura Modular

El sistema está diseñado con **separación completa** entre módulo base y configuración de comandos:

```
serial_input_command/
├── 🔒 MÓDULO BASE (Nunca modificar)
│   ├── serial_input_command.h              # Interfaz principal del parser
│   ├── serial_input_command.cpp            # Core: parsing, detección y ejecución
│   └── serial_input_command_define_help.h  # Sistema de ayuda integrado
│
└── 🔧 CONFIGURACIÓN (Personalizar según proyecto)
    ├── serial_input_command_define_commands.h             # Declaraciones de comandos personalizados
    ├── serial_input_command_define_commands.cpp           # Implementación de comandos personalizados  
    ├── serial_input_command_define_commands_functions.h   # Funciones auxiliares para comandos
    ├── serial_input_command_define_commands_functions.cpp # Implementación de funciones auxiliares
    ├── serial_input_command_define_help.cpp               # Lista personalizada de ayuda
    └── serial_input_command_define_help.h                 # (Ya incluido en base - ver arriba)
```

### **🎯 Filosofía de Diseño**
- **Módulo base inmutable**: El parser y sistema de ayuda nunca se modifican entre proyectos
- **Comandos definidos por usuario**: Toda la lógica de comandos está en archivos de configuración
- **Sistema de ayuda automático**: Solo `HELP`, `INFO`, `AYUDA` son comandos implícitos
- **Flexibilidad total**: Desde comandos simples hasta sistemas complejos de configuración

---

## 🚀 Inicio Rápido

### **1️⃣ Incluir el módulo en tu proyecto**
```cpp
#include "serial_input_command/serial_input_command.h"
```

### **2️⃣ Inicializar en tu aplicación**
```cpp
void app_main() 
{
    // Inicializar sistema de comandos serie
    SerialInputCommand::begin();
    
    printUart("Sistema de comandos serie iniciado");
    
    // Bucle principal
    while(1) {
        // Procesar entrada serie automáticamente
        SerialInputCommand::input();
        
        vTaskDelay(pdMS_TO_TICKS(10)); // Polling cada 10ms
    }
}
```

### **3️⃣ Usar comandos desde terminal**
```bash
# Ejemplos de comandos básicos
HELP                    # Mostrar todos los comandos disponibles
HELP CONFIG             # Mostrar ayuda específica de CONFIG
CONFIG GET temperature  # Obtener valor de configuración
CONFIG SET CFG_NTP_SERVER=pool.ntp.org   # Establecer valor de configuración
REBOOT                  # Reiniciar sistema
```

---

## 📁 Estructura de Archivos

### **🔒 Módulo Base (No Modificar)**

#### **`serial_input_command.h` & `serial_input_command.cpp`**
- Parser principal de comandos de entrada
- Detección automática de comandos y extracción de argumentos
- Sistema de ayuda integrado (`HELP`, `INFO`, `AYUDA`)
- Gestión de entrada serie con buffer interno

#### **`serial_input_command_define_help.h`**
- Declaraciones del sistema de ayuda
- Funciones de filtrado y búsqueda de comandos
- Interfaz para mostrar ayuda contextual

### **🔧 Configuración Personalizable**

#### **`serial_input_command_define_commands.h` & `.cpp`**
**Propósito**: Definir todos los comandos específicos del proyecto

```cpp
// Ejemplo en serial_input_command_define_commands.cpp
bool runInputCommand(std::string& inputCompleted) {
    
    // Comando CONFIG con argumentos
    if (inputCompleted.find("CONFIG") == 0) {
        std::string arg = _getArgument(inputCompleted, "CONFIG");
        return handleConfigCommand(arg);
    }
    
    // Comando REBOOT simple
    if (inputCompleted == "REBOOT") {
        printUart("Reiniciando sistema...");
        esp_restart();
        return true;
    }
    
    // Comando TEST con subcomandos
    if (inputCompleted.find("TEST") == 0) {
        std::string arg = _getArgument(inputCompleted, "TEST");
        return handleTestCommand(arg);
    }
    
    return false; // Comando no reconocido
}
```

#### **`serial_input_command_define_commands_functions.h` & `.cpp`**
**Propósito**: Funciones auxiliares para validación, parsing y operaciones de comandos

```cpp
// Funciones de utilidad para comandos
bool isNumeric(const std::string& value);              // Validar números
bool testConfigName(std::string configName);           // Validar nombres de config
bool setConfigNameValue(const char* configName, std::string& value); // Establecer configuración
void printUartBufferPorLineas();                       // Mostrar logs en serie
bool splitArgumentByNameAndValue(const std::string& argument, 
                                std::string& configName, 
                                std::string& configValue); // Parser name=value
```

#### **`serial_input_command_define_help.cpp`**
**Propósito**: Lista personalizada de comandos y sus descripciones para el sistema de ayuda

```cpp
// Estructura de ayuda personalizada
static const HelpEntry helpEntries[] = {
    {"CONFIG GET <name>", "Obtener valor de configuración"},
    {"CONFIG SET <name>=<value>", "Establecer valor de configuración"},
    {"CONFIG LIST", "Listar todas las configuraciones"},
    {"REBOOT", "Reiniciar el sistema"},
    {"MEMFREE", "Mostrar memoria libre"},
    {"WIFI STATUS", "Estado de conexión WiFi"},
    // ... más comandos según proyecto
};
```

---

## 🎯 Comandos Disponibles

### **🔧 Comandos de Sistema (Implícitos)**
```bash
HELP                # Mostrar todos los comandos disponibles
HELP <filtro>       # Filtrar comandos por palabra clave  
INFO                # Alias de HELP
AYUDA               # Alias de HELP en español
```

### **📊 Comandos de Configuración (Personalizables)**
```bash
# Gestión de configuración
CONFIG GET <nombre>           # Obtener valor: CONFIG GET temperature
CONFIG SET <nombre>=<valor>   # Establecer valor: CONFIG SET CFG_LOG_LEVEL_ESP32=3
CONFIG LIST                   # Listar todas las configuraciones disponibles
CONFIG SAVE                   # Guardar configuración en memoria no volátil
CONFIG RESET                  # Restaurar configuración por defecto
```

### **🧪 Comandos de Testing (Personalizables)**
```bash
# Comandos de prueba
TEST RELAYS          # Recorrer los relés 1..12 uno a uno
TEST LEDS            # Recorrer todos los leds de la placa principal y placa interface
TEST WIFI            # Probar conectividad WiFi
TEST ALL             # Ejecutar todas las pruebas
```

### **🔍 Comandos de Monitoreo (Personalizables)**
```bash
# Información del sistema
REBOOT               # Reiniciar ESP32
MEMFREE              # Mostrar memoria libre disponible
VERSION              # Mostrar versión del firmware
UPTIME               # Tiempo de funcionamiento
STATUS               # Estado general del sistema
LOGS                 # Mostrar últimos logs del buffer
```

### **🌐 Comandos de Red (Personalizables)**
```bash
# Gestión WiFi
WIFI STATUS          # Estado de conexión actual
WIFI SCAN            # Escanear redes disponibles
WIFI CONNECT <ssid> <pass>  # Conectar a red específica
WIFI DISCONNECT      # Desconectar WiFi
```

---

## 💻 API Principal

### **🚀 Clase SerialInputCommand**

#### **Inicialización y Control Principal**
```cpp
static void begin();           // Inicializar sistema de comandos serie
static void input();           // Procesar entrada serie (llamar en loop principal)
```

#### **Utilidades de Parsing**
```cpp
static bool splitArgumentByNameAndValue(const std::string& argument, 
                                       std::string& configName, 
                                       std::string& configValue);
// Parser para argumentos tipo "name=value"
```

#### **Funciones Internas (Privadas)**
```cpp
static std::string _getArgument(const std::string& input, 
                               const std::string& command, 
                               bool print_required = false);
// Extraer argumentos de comandos

static void _printHelp(const std::string& filter);
// Mostrar ayuda filtrada

static bool runInputCommand(std::string& inputCompleted);
// Ejecutar comando detectado (implementado en archivos de configuración)
```

---

## 🧪 Ejemplo de Uso Completo

### **📡 Sistema de Control por Serie**
```cpp
#include "serial_input_command/serial_input_command.h"

void app_main() 
{
    printUart("Iniciando sistema de control por comandos serie");
    
    // 🚀 1. Inicialización del sistema
    SerialInputCommand::begin();
    
    // 🔧 2. Otros sistemas del proyecto
    inicializarSistemas();
    
    printUart("Sistema listo. Usa 'HELP' para ver comandos disponibles");
    
    // 🔄 3. Bucle principal con procesamiento de comandos
    while(1) 
    {
        // ⚡ Procesamiento automático de comandos serie
        SerialInputCommand::input();
        
        // 🔄 Otros procesos del sistema
        procesarSistemaPrincipal();
        
        vTaskDelay(pdMS_TO_TICKS(10)); // Polling rápido para responsividad
    }
}

// 🔧 Inicialización de otros sistemas
void inicializarSistemas() 
{
    // Inicializar WiFi, LEDs, etc.
    // ...
}

// 🔄 Procesamiento principal del sistema
void procesarSistemaPrincipal() 
{
    static uint32_t lastProcessTime = 0;
    uint32_t currentTime = esp_timer_get_time() / 1000;
    
    if (currentTime - lastProcessTime > 1000) { // Cada segundo
        
        // Monitoreo de estado cada 30 segundos
        static uint32_t lastStatusTime = 0;
        if (currentTime - lastStatusTime > 30000) {
            mostrarEstadoSistema();
            lastStatusTime = currentTime;
        }
        
        lastProcessTime = currentTime;
    }
}

// 📊 Mostrar estado del sistema
void mostrarEstadoSistema() 
{
    printf("\n=== Estado del Sistema ===\n");
    printf("Uptime: %lu segundos\n", esp_timer_get_time() / 1000000);
    printf("Memoria libre: %lu bytes\n", esp_get_free_heap_size());
    printf("========================\n\n");
}
```

### **🛠️ Implementación de Comandos Personalizados**

#### **En `serial_input_command_define_commands.cpp`**
```cpp
bool runInputCommand(std::string& inputCompleted) 
{
    // ⚙️ Comandos de configuración
    if (inputCompleted.find("CONFIG") == 0) {
        std::string arg = _getArgument(inputCompleted, "CONFIG");
        return handleConfigCommand(arg);
    }
    
    // 🧪 Comandos de testing
    if (inputCompleted.find("TEST") == 0) {
        std::string arg = _getArgument(inputCompleted, "TEST");
        return handleTestCommand(arg);
    }
    
    // 🔄 Comandos de control
    if (inputCompleted == "REBOOT") {
        printf("Reiniciando sistema en 3 segundos...\n");
        vTaskDelay(pdMS_TO_TICKS(3000));
        esp_restart();
        return true;
    }
    
    // 📊 Comandos de información
    if (inputCompleted == "STATUS") {
        mostrarEstadoCompleto();
        return true;
    }
    
    if (inputCompleted == "MEMFREE") {
        printf("Memoria libre: %lu bytes\n", esp_get_free_heap_size());
        return true;
    }
    
    return false; // Comando no reconocido
}

// 🔧 Manejo de comandos CONFIG
bool handleConfigCommand(const std::string& arg) {
    if (arg.find("GET") == 0) {
        std::string configName = arg.substr(4); // Quitar "GET "
        return printConfigByName(configName);
    }
    
    if (arg.find("SET") == 0) {
        std::string setArg = arg.substr(4); // Quitar "SET "
        std::string configName, configValue;
        
        if (SerialInputCommand::splitArgumentByNameAndValue(setArg, configName, configValue)) {
            return setConfigNameValue(configName.c_str(), configValue);
        } else {
            printf("Error: Usa formato CONFIG SET nombre=valor\n");
            return false;
        }
    }
    
    if (arg == "LIST") {
        mostrarTodasLasConfiguraciones();
        return true;
    }
    
    printf("Error: Subcomando CONFIG no reconocido. Usa HELP CONFIG\n");
    return false;
}

// 🧪 Manejo de comandos TEST
bool handleTestCommand(const std::string& arg) {
    if (arg == "ALL") {
        printf("Ejecutando todas las pruebas...\n");
        return true;
    }
    
    printf("Error: Comando TEST no reconocido. Usa HELP TEST\n");
    return false;
}

```

#### **En `serial_input_command_define_help.cpp`**
```cpp
// Lista completa de ayuda personalizada
static const HelpEntry helpEntries[] = {
    // Comandos de sistema
    {"HELP [filtro]", "Mostrar comandos disponibles (opcionalmente filtrados)"},
    {"STATUS", "Mostrar estado general del sistema"},
    {"REBOOT", "Reiniciar el ESP32"},
    {"MEMFREE", "Mostrar memoria libre disponible"},
    {"VERSION", "Mostrar versión del firmware"},
    
    // Comandos de configuración
    {"CONFIG GET <nombre>", "Obtener valor de configuración (ej: CONFIG GET temperature)"},
    {"CONFIG SET <nombre>=<valor>", "Establecer configuración (ej: CONFIG SET CFG_LOG_LEVEL_ESP32=3)"},
    {"CONFIG LIST", "Listar todas las configuraciones disponibles"},
    {"CONFIG SAVE", "Guardar configuración en memoria no volátil"},
    {"CONFIG RESET", "Restaurar configuración por defecto"},
    
    // Comandos de testing
    {"TEST RELAYS", "Recorrer los relés 1..12 uno a uno"},
    
    // Comandos de red (si están disponibles)
    {"WIFI STATUS", "Estado de conexión WiFi"},
    {"WIFI SCAN", "Escanear redes WiFi disponibles"},
};

void printHelpList(const std::string& filter) {
    printf("\n=== Comandos Disponibles ===\n");
    
    for (const auto& entry : helpEntries) {
        if (filter.empty() || 
            std::string(entry.command).find(filter) != std::string::npos ||
            std::string(entry.description).find(filter) != std::string::npos) {
            
            printf("%-30s : %s\n", entry.command, entry.description);
        }
    }
    
    printf("============================\n");
    if (!filter.empty()) {
        printf("Filtrado por: '%s'\n", filter.c_str());
    }
    printf("Usa 'HELP <comando>' para ayuda específica\n\n");
}
```

---

## ✨ Características Avanzadas

### **🔍 Sistema de Ayuda Inteligente**
```bash
# Ayuda general
HELP                    # Todos los comandos

# Ayuda filtrada por palabra clave  
HELP CONFIG             # Solo comandos relacionados con CONFIG
HELP TEST               # Solo comandos de testing
HELP EPROM              # Solo comandos de EPROM

# Búsqueda parcial
HELP conf               # Encuentra comandos con "conf" (CONFIG)
HELP net                # Encuentra comandos con "net" (NETWORK)
```

### **🔧 Parser de Argumentos Inteligente**
```cpp
// Parsing automático de argumentos tipo "name=value"
std::string configName, configValue;
if (SerialInputCommand::splitArgumentByNameAndValue("temperature=25.5", 
                                                   configName, configValue)) {
    // configName = "temperature"
    // configValue = "25.5"
}

// Extracción de argumentos complejos
std::string arg = _getArgument("CONFIG SET temperature=25.5", "CONFIG");
// arg = "SET temperature=25.5"
```

### **📊 Validación de Datos Integrada**
```cpp
// Funciones de utilidad disponibles
bool isNumeric(const std::string& value);              // Validar números
bool testConfigName(std::string configName);           // Validar nombres de configuración
bool testConfigValue(const char* configName, std::string& value); // Validar valores

// Ejemplo de uso
if (isNumeric(configValue)) {
    float temp = std::stof(configValue);
    if (temp >= 0.0f && temp <= 100.0f) {
        // Valor válido para temperatura
    }
}
```

### **📝 Buffer de Logs Personalizado**
```cpp
// Mostrar logs del sistema vía comandos
void printUartBufferPorLineas();   // Función integrada para mostrar logs

// Uso en comandos
if (inputCompleted == "LOGS") {
    printf("=== Últimos logs del sistema ===\n");
    printUartBufferPorLineas();
    return true;
}
```

---

## 🚀 Ventajas del Sistema Modular

### **✅ Desarrollo y Mantenimiento**
- **Módulo base inmutable**: `serial_input_command.h/cpp` nunca se modifican entre proyectos
- **Comandos personalizables**: Toda la lógica específica en archivos de configuración
- **Sistema de ayuda automático**: Se actualiza automáticamente al agregar comandos
- **Testing simplificado**: Comandos de prueba integrados y extensibles

### **✅ Reutilización y Portabilidad**
- **Plug & Play**: Copia el módulo y personaliza solo los archivos de comandos
- **Escalabilidad ilimitada**: Desde comandos simples hasta sistemas complejos
- **Compatibilidad universal**: Funciona con cualquier proyecto ESP-IDF
- **Aplicabilidad amplia**: Termostatos, domótica, IoT, sistemas industriales

### **✅ Usabilidad y Control**
- **Interfaz uniforme**: Mismo sistema de comandos para todos los proyectos
- **Ayuda contextual**: Sistema HELP integrado con filtrado inteligente
- **Feedback inmediato**: Respuestas claras y mensajes de error descriptivos
- **Control total**: Acceso a todas las funciones del sistema vía comandos

### **✅ Depuración y Diagnóstico**
- **Acceso directo**: Control inmediato de hardware y configuración
- **Monitoreo en tiempo real**: Comandos de estado y información
- **Testing integrado**: Comandos de prueba para validar funcionamiento
- **Logging accesible**: Visualización de logs vía comandos serie

---

## ⚠️ Notas Críticas de Implementación

### **🔧 Integración en Bucle Principal**
```cpp
// ✅ CORRECTO - Polling frecuente para responsividad
while(1) {
    SerialInputCommand::input();        // Procesar comandos
    // ... otras tareas del sistema
    vTaskDelay(pdMS_TO_TICKS(10));      // Delay corto (10ms)
}

// ❌ INCORRECTO - Polling muy lento
while(1) {
    SerialInputCommand::input();
    vTaskDelay(pdMS_TO_TICKS(1000));    // 1 segundo es demasiado lento
}
```

### **🏗️ Arquitectura de Comandos**
```cpp
// 🔒 MÓDULO BASE (No modificar nunca)
serial_input_command.h                    // Interfaz principal
serial_input_command.cpp                  // Parser y sistema core
serial_input_command_define_help.h        // Sistema de ayuda

// 🔧 CONFIGURACIÓN (Personalizar según proyecto)
serial_input_command_define_commands.*           // Comandos específicos
serial_input_command_define_commands_functions.* // Funciones auxiliares
serial_input_command_define_help.cpp             // Lista de ayuda personalizada
```

### **📡 Configuración de Puerto Serie**
```cpp
// Asegurar configuración correcta del puerto serie en ESP-IDF
// En sdkconfig o menuconfig:
// CONFIG_ESP_CONSOLE_UART_DEFAULT=y
// CONFIG_ESP_CONSOLE_UART_NUM=0
// CONFIG_ESP_CONSOLE_UART_BAUDRATE=115200

// En el código de inicialización:
SerialInputCommand::begin();  // Inicializa automáticamente el sistema
```

### **📁 Integración en Proyecto ESP-IDF**
```cmake
# En CMakeLists.txt del componente principal
set(COMPONENT_SRCS 
    "main.cpp"
    "serial_input_command/serial_input_command.cpp"
    "serial_input_command/serial_input_command_define_commands.cpp"
    "serial_input_command/serial_input_command_define_commands_functions.cpp"
    "serial_input_command/serial_input_command_define_help.cpp"
    # ... otros archivos del proyecto
)

set(COMPONENT_ADD_INCLUDEDIRS 
    "."
    "serial_input_command"
)

register_component()
```

---

## 📝 Historial de Desarrollo

### **🔄 v2.0 - Refactorización Modular (Actual)**
- ✅ Separación completa en módulo base + configuración de comandos
- ✅ Arquitectura de responsabilidades claramente definida  
- ✅ Sistema de ayuda contextual con filtrado inteligente
- ✅ Compatibilidad con ESP-IDF v5.5.1
- ✅ Documentación completa y ejemplos de uso

### **🔄 v1.5 - Mejoras de Usabilidad**
- ✅ Parser de argumentos mejorado con soporte name=value
- ✅ Funciones de validación integradas
- ✅ Sistema de ayuda con filtros y búsqueda parcial
- ✅ Mejores mensajes de error y feedback

### **🔄 v1.0 - Implementación Base**
- ✅ Parser básico de comandos serie
- ✅ Sistema de ayuda implícito (HELP, INFO, AYUDA)
- ✅ Estructura modular para comandos personalizados
- ✅ Integración con ESP-IDF desde Arduino

---

**📧 Soporte**: Para dudas sobre implementación o contribuciones, revisar los archivos de documentación en la carpeta del módulo.

**🐛 Bugs**: Los errores reportados se documentan en archivos de log del proyecto principal.

**🔄 Cambios**: Las modificaciones se registran en archivos de resumen de refactorización del proyecto principal.
