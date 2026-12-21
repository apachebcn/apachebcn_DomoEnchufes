#include "CONFIG.h"
#pragma once

#include "esp_http_server.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

extern httpd_uri_t api_get_uri;
extern httpd_uri_t api_set_uri;

#endif  // CONFIG_COMPILE_WITH_NETWORK
