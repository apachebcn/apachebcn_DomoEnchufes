/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-10-09
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'Gestor de enchufes por WiFi' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <cstdio>

#include "buttons_view.h"
#include "config_var/config_var.h"
#include "shiftbus_165_595/shiftbus.h"
#include "shiftbus_165_595/shiftbutton.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"


// Escapa un texto para poder inyectarlo dentro de un string JSON embebido en <script>
static std::string jsonEscape(const std::string& text)
{
    std::string out;
    out.reserve(text.size() + 8);

    for (char c : text)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '<':  out += "\\u003c"; break;   // evita cerrar el <script> desde un nombre
            case '>':  out += "\\u003e"; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default:
                if (static_cast<unsigned char>(c) < 0x20)
                {
                    char buf[8];
                    snprintf(buf, sizeof(buf), "\\u%04x", static_cast<unsigned char>(c));
                    out += buf;
                }
                else
                {
                    out += c;
                }
                break;
        }
    }

    return out;
}


// Valor de una variable de configuración por id; "undefined" si no existe
static std::string cfgValue(int32_t id)
{
    std::string value = ConfigVar::getValueByIdOrUndefined(id);
    return (value == "undefined") ? std::string("") : value;
}


static int32_t buttonBaseId(uint8_t n)
{
    return 1000 + (static_cast<int32_t>(n) - 1) * 100;
}


// Normaliza una cadena de bits: sólo '0'/'1', longitud exacta y relleno a la derecha
static std::string bitsString(const std::string& value, size_t len)
{
    std::string out;

    for (char c : value)
    {
        if (out.size() >= len) break;
        out += (c == '1') ? '1' : '0';
    }

    while (out.size() < len)
    {
        out += '0';
    }

    return out;
}


ButtonsView::ButtonView ButtonsView::get(uint8_t n)
{
    ButtonView view = {};
    view.n = n;

    const int32_t base = buttonBaseId(n);

    view.enabled        = (cfgValue(base + 0) == "1");
    view.name           = cfgValue(base + 10);
    view.propagate      = bitsString(cfgValue(base + 20), BUTTONS_VIEW_TOTAL);
    view.timerOnEnable  = (cfgValue(base + 30) == "1");
    view.timerOnDays    = bitsString(cfgValue(base + 40), 7);
    view.timerOnTime    = cfgValue(base + 50);
    view.timerOffEnable = (cfgValue(base + 60) == "1");
    view.timerOffDays   = bitsString(cfgValue(base + 70), 7);
    view.timerOffTime   = cfgValue(base + 80);

    if (view.name.empty())
    {
        char buf[16];
        snprintf(buf, sizeof(buf), "Button %d", static_cast<int>(n));
        view.name = buf;
    }

    // El estado que se publica es el de los relés (placa main), no una copia
    // interna: así la web nunca enseña algo distinto de lo que está activo.
    view.state = shiftbusPlugIsOn(n);
    view.onSeconds = view.state ? shiftbusPlugOnSeconds(n) : 0;

    return view;
}


std::string ButtonsView::toJson()
{
    std::string json = "[";

    for (uint8_t n = 1; n <= BUTTONS_VIEW_TOTAL; n++)
    {
        ButtonView view = get(n);

        if (n > 1)
        {
            json += ",";
        }

        json += "{\"n\":" + std::to_string(view.n);
        json += ",\"en\":" + std::string(view.enabled ? "1" : "0");
        json += ",\"name\":\"" + jsonEscape(view.name) + "\"";
        json += ",\"prop\":\"" + jsonEscape(view.propagate) + "\"";
        json += ",\"tonEn\":" + std::string(view.timerOnEnable ? "1" : "0");
        json += ",\"tonDays\":\"" + jsonEscape(view.timerOnDays) + "\"";
        json += ",\"tonTime\":\"" + jsonEscape(view.timerOnTime) + "\"";
        json += ",\"toffEn\":" + std::string(view.timerOffEnable ? "1" : "0");
        json += ",\"toffDays\":\"" + jsonEscape(view.timerOffDays) + "\"";
        json += ",\"toffTime\":\"" + jsonEscape(view.timerOffTime) + "\"";
        json += ",\"state\":" + std::string(view.state ? "1" : "0");
        json += ",\"onSec\":" + std::to_string(view.onSeconds);
        json += "}";
    }

    json += "]";

    return json;
}


std::string ButtonsView::enablesDigest()
{
    std::string digest;

    for (uint8_t n = 1; n <= BUTTONS_VIEW_TOTAL; n++)
    {
        digest += (cfgValue(buttonBaseId(n)) == "1") ? '1' : '0';
    }

    return digest;
}

#endif // CONFIG_COMPILE_WITH_NETWORK
