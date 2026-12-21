# CREAR NUEVO END POINT CON PAGINA HTML

Se copian los 4 ficheros de a continuación en una carpeta de html_pages
donde se sustituye "example" por un nombre que corresponde a nuestra uri
se sustituye **{URL}** por nuestro endpoint de escucha

Se ha de incluir en **webserver/webserver_register_uri.cpp** nuestro uri en **httpd_register_uri_handler()**<br>
Ejemplo: httpd_register_uri_handler(server, &example_uri);

Se ha de incluir en **webserver/webserver_register_uri.h** carpeta y fichero **html_page.h**<br>
Ejemplo: #include "html_pages/example/html_page.h"

Se ha de incluir en CMakeLists.txt el fichero html_page.cpp<br>
Ejemplo: html_pages/example/html_page.cpp

FICHERO html_page.h
```
#pragma once
#include "CONFIG_GLOBAL_DEFINES_AND_VARS.h"


#if COMPILE_WITH_NETWORK == 1

#include "esp_http_server.h"

extern httpd_uri_t example_uri;

#endif  // COMPILE_WITH_NETWORK
```

FICHERO html_page.cpp
```
#include "CONFIG_GLOBAL_DEFINES_AND_VARS.h"


#if COMPILE_WITH_NETWORK == 1

#include <string>
#include <map>
#include <cstring>
#include "esp_err.h"
#include "esp_http_server.h"

#include "webserver/webserver_render.h"
#include "html_template.h"

const char* get_html_page__example_uri()
{
    // MAPEO DE VARIABLES
    std::map<std::string, std::string> vars = {
        {"title", "hello"},
    };

    return build_html_page(std::string(html_template__example), vars, true);
}

DEFINE_URI_LOGIN_OR_AUTH(
    example_uri,                   // nombre de la variable uri
    "/{URL}",                        // ruta del navegador
    get_html_page__example_uri     // función que genera el HTML
)

#endif  // COMPILE_WITH_NETWORK
```

Fichero html_template.h
```
#pragma once
#include "CONFIG_GLOBAL_DEFINES_AND_VARS.h"


#if COMPILE_WITH_NETWORK == 1

extern const char* html_template__example;

#endif  // COMPILE_WITH_NETWORK
```

Fichero html_template.cpp
```
#include "CONFIG_GLOBAL_DEFINES_AND_VARS.h"


#if COMPILE_WITH_NETWORK == 1

#include "html_template.h"

const char* html_template__example = R"=====(  *** HTML CODE HERE ***  )=====";

#endif  // COMPILE_WITH_NETWORK
```
