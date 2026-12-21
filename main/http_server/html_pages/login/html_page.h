/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2026-08-16
 * @license     MIT License
 *
 * @details
 * Endpoints de login (GET/POST) y logout para el login estándar por cookie.
 */
#include "CONFIG.h"

#pragma once

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include "esp_http_server.h"

extern httpd_uri_t login_get_uri;
extern httpd_uri_t login_post_uri;
extern httpd_uri_t logout_uri;

#endif  // CONFIG_COMPILE_WITH_NETWORK
