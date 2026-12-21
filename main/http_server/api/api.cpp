#include "CONFIG.h"


#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <string>

#include "api.h"
#include "config_var/config_var.h"
#include "webserver/webserver.h"
#include "shiftbus_165_595/shiftbus.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "shiftbus_165_595/custom/shiftbus_actions.h"


static bool apiKeyMatches(httpd_req_t* req)
{
    const std::string expected = ConfigVar::getValueByName("CFG_NETWORK_APIKEY");
    if (expected.empty())
    {
        return false;
    }

    return Webserver.getReqVar(req, "apikey") == expected;
}


static std::string apiStateJson()
{
    std::string json = "{";

    for (uint8_t n = 1; n <= SB_RELAY_BUTTON_COUNT; ++n)
    {
        if (n > 1)
        {
            json += ",";
        }
        json += "\"" + std::to_string(n) + "\":";
        json += shiftbusPlugIsOn(n) ? "1" : "0";
    }

    json += "}";
    return json;
}


static esp_err_t sendJson(httpd_req_t* req, const char* status, const std::string& body)
{
    httpd_resp_set_status(req, status);
    httpd_resp_set_type(req, "application/json");
    return httpd_resp_sendstr(req, body.c_str());
}


static esp_err_t handleApiGet(httpd_req_t* req)
{
    Webserver.setNoCacheHeaders(req);

    if (!apiKeyMatches(req))
    {
        return sendJson(req, "401 Unauthorized", "{\"error\":\"invalid apikey\"}");
    }

    return sendJson(req, "200 OK", apiStateJson());
}


static esp_err_t handleApiSet(httpd_req_t* req)
{
    Webserver.setNoCacheHeaders(req);

    if (!apiKeyMatches(req))
    {
        return sendJson(req, "401 Unauthorized", "{\"error\":\"invalid apikey\"}");
    }

    for (uint8_t n = 1; n <= SB_RELAY_BUTTON_COUNT; ++n)
    {
        const std::string value = Webserver.getReqVar(req, std::to_string(n));
        if (value != "0" && value != "1")
        {
            continue;
        }

        ShiftButtonClass* button = shiftbusPanel().getButton(static_cast<size_t>(n - 1));
        shiftbusSetPlug(button, value == "1", "API");
    }

    return sendJson(req, "200 OK", apiStateJson());
}


httpd_uri_t api_get_uri = {
    .uri = "/get",
    .method = HTTP_GET,
    .handler = handleApiGet,
    .user_ctx = NULL
};

httpd_uri_t api_set_uri = {
    .uri = "/set",
    .method = HTTP_GET,
    .handler = handleApiSet,
    .user_ctx = NULL
};

#endif  // CONFIG_COMPILE_WITH_NETWORK
