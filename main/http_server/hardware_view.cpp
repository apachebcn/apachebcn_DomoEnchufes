/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-18
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#if CONFIG_COMPILE_WITH_NETWORK == 1

#include <cstdio>
#include <string>
#include <vector>

#include "driver/gpio.h"

#include "hardware_view.h"
#include "http_server/buttons_view.h"
#include "shiftbus_165_595/shiftbus.h"
#include "shiftbus_165_595/shiftbutton.h"
#include "shiftbus_165_595/custom/shiftbus_define.h"
#include "relays595/relays595.h"
#include "relays595/custom/relays595_define.h"
#include "status_leds/custom/status_leds_define.h"


namespace
{
// Nivel alto del bus del panel (3,3 V). El bajo son 0 V.
constexpr const char* HW_VOLTS_HIGH = "3.3";

// El 165 llama A..H a sus entradas paralelas (A = bit 0 ... H = bit 7)
const char* const PIN_NAME_165[8] = {"A", "B", "C", "D", "E", "F", "G", "H"};
const char* const PIN_NAME_595[8] = {"QA", "QB", "QC", "QD", "QE", "QF", "QG", "QH"};


std::string jsonEscape(const std::string& text)
{
    std::string out;
    out.reserve(text.size() + 8);

    for (char c : text)
    {
        switch (c)
        {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '<':  out += "\\u003c"; break;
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


std::string hexByte(uint8_t value)
{
    char buf[8];
    snprintf(buf, sizeof(buf), "0x%02X", value);
    return buf;
}


// Nombre del botón registrado en una entrada concreta ("" si no hay ninguno)
std::string buttonNameAt(const std::vector<ShiftButtonClass*>& buttons, uint8_t chip, uint8_t bit)
{
    for (size_t i = 0; i < buttons.size(); ++i)
    {
        ShiftButtonClass* button = buttons[i];

        if (button == nullptr || button->getChipNum() != chip || button->getBitNum() != bit)
        {
            continue;
        }

        const uint8_t n = static_cast<uint8_t>(i + 1);
        if (n <= ButtonsView::BUTTONS_VIEW_TOTAL)
        {
            return ButtonsView::get(n).name;
        }

        return button->getName();
    }

    return std::string();
}


// Pata de un chip: nombre, bit, nivel lógico, voltaje y etiqueta asociada
void appendPin(std::string& out, const char* pinName, uint8_t bit, bool level, const std::string& label, const char* labelKey)
{
    out += "{\"pin\":\"";
    out += pinName;
    out += "\",\"bit\":";
    out += std::to_string(bit);
    out += ",\"level\":";
    out += level ? "1" : "0";
    out += ",\"volts\":";
    out += level ? HW_VOLTS_HIGH : "0";
    out += ",\"";
    out += labelKey;
    out += "\":\"";
    out += jsonEscape(label);
    out += "\"}";
}
}


std::string HardwareView::toJson()
{
    ShiftBusClass& panel = shiftbusPanel();
    const std::vector<ShiftButtonClass*>& buttons = panel.getAllButtons();

    std::string out;
    out.reserve(6144);

    out += "{\"panelReady\":";
    out += panel.isReady() ? "true" : "false";
    out += ",\"logicVolts\":";
    out += HW_VOLTS_HIGH;

    // GPIO del bus del panel: la página de test los pinta en las patas de
    // control (latch, reloj, serie) de la réplica de cada chip.
    out += ",\"bus\":{\"load\":";
    out += std::to_string(SB_PANEL_PIN_LOAD);
    out += ",\"clock\":";
    out += std::to_string(SB_PANEL_PIN_CLOCK);
    out += ",\"data165\":";
    out += std::to_string(SB_PANEL_PIN_DATA_165);
    out += ",\"data595\":";
    out += std::to_string(SB_PANEL_PIN_DATA_595);
    out += ",\"enable595\":";
    out += std::to_string(SB_PANEL_PIN_ENABLE_595);
    out += "}";

    // ===================== Botones =====================
    out += ",\"buttons\":[";

    bool firstButton = true;

    for (size_t i = 0; i < buttons.size(); ++i)
    {
        ShiftButtonClass* button = buttons[i];
        if (button == nullptr)
        {
            continue;
        }

        const uint8_t n = static_cast<uint8_t>(i + 1);
        const bool configured = (n <= ButtonsView::BUTTONS_VIEW_TOTAL);
        const ButtonsView::ButtonView view = configured ? ButtonsView::get(n) : ButtonsView::ButtonView{};

        if (!firstButton)
        {
            out += ',';
        }
        firstButton = false;

        out += "{\"n\":";
        out += std::to_string(n);
        out += ",\"name\":\"";
        out += jsonEscape(configured ? view.name : button->getName());
        out += "\",\"chip\":";
        out += std::to_string(button->getChipNum());
        out += ",\"bit\":";
        out += std::to_string(button->getBitNum());
        out += ",\"enabled\":";
        out += (!configured || view.enabled) ? "true" : "false";
        out += ",\"pressed\":";
        out += button->isPressed() ? "true" : "false";
        out += ",\"longPress\":";
        out += button->isLongPress() ? "true" : "false";
        out += ",\"on\":";
        out += shiftbusPlugIsOn(n) ? "true" : "false";
        out += "}";
    }

    out += "]";

    // ===================== Chips 165 (entradas + botones) =====================
    out += ",\"chips165\":[";

    for (uint8_t chip = 0; chip < panel.getChipCount165(); ++chip)
    {
        if (chip > 0)
        {
            out += ',';
        }

        out += "{\"name\":\"USW";
        out += std::to_string(chip + 1);
        out += "\",\"byte\":\"";
        out += hexByte(panel.getInputByte(chip));
        out += "\",\"pins\":[";

        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            if (bit > 0)
            {
                out += ',';
            }

            // getInput() ya viene invertida si el cableado es activo a nivel bajo:
            // el voltaje mostrado es el del pin, no el estado lógico del botón.
            const bool level = (SB_PANEL_ACTIVE_LOW_165 != 0) ? !panel.getInput(chip, bit)
                                                              : panel.getInput(chip, bit);
            const std::string name = buttonNameAt(buttons, chip, bit);

            appendPin(out, PIN_NAME_165[bit], bit, level, name.empty() ? "-" : name, "button");
        }

        out += "]}";
    }

    out += "]";

    // ===================== Chips 595 del panel (LEDs) =====================
    out += ",\"chips595Panel\":[";

    bool first = true;

    for (uint8_t chain = 0; chain < panel.getChainCount595(); ++chain)
    {
        const uint16_t word = panel.getOutputWord(chain);

        for (uint8_t chip = 0; chip < panel.getChipCount595(chain); ++chip)
        {
            if (!first)
            {
                out += ',';
            }
            first = false;

            out += "{\"chain\":";
            out += std::to_string(chain);
            out += ",\"name\":\"ULEDS";
            out += std::to_string(chip + 1);
            out += "\",\"byte\":\"";
            out += hexByte(static_cast<uint8_t>((word >> (chip * 8)) & 0xFF));
            out += "\",\"pins\":[";

            for (uint8_t bit = 0; bit < 8; ++bit)
            {
                if (bit > 0)
                {
                    out += ',';
                }

                // El LED que cuelga de cada salida no sigue el orden de los bits
                // (ver SB_PANEL_LED_BITS), así que la etiqueta sale del mapa.
                const uint8_t bitInChain = static_cast<uint8_t>(chip * 8 + bit);
                const bool level = ((word >> bitInChain) & 0x01) != 0;
                const int8_t led = panelLedOfBit(bitInChain);
                const std::string label = (led > 0) ? ("LED " + std::to_string(led)) : "-";

                appendPin(out, PIN_NAME_595[bit], bit, level, label, "led");
            }

            out += "]}";
        }
    }

    out += "]";

    // ===================== Chips 595 de relés =====================
    // Bus propio de los relés (no comparte CLOCK/LATCH con el panel)
    out += ",\"relayBus\":{\"latch\":";
    out += std::to_string(RL595_PIN_LATCH);
    out += ",\"clock\":";
    out += std::to_string(RL595_PIN_CLOCK);
    out += ",\"data\":";
    out += std::to_string(RL595_PIN_DATA);
    out += ",\"enable\":";
    out += std::to_string(RL595_PIN_ENABLE);
    out += "}";

    out += ",\"chips595Relays\":{\"ready\":";
    out += Relays595.isReady() ? "true" : "false";
    out += ",\"chips\":[";

    for (uint8_t chip = 0; chip < RL595_CHIP_COUNT; ++chip)
    {
        if (chip > 0)
        {
            out += ',';
        }

        out += "{\"name\":\"URELAYS";
        out += std::to_string(chip + 1);
        out += "\",\"byte\":\"";
        out += hexByte(Relays595.getByte(chip));
        out += "\",\"pins\":[";

        for (uint8_t bit = 0; bit < 8; ++bit)
        {
            if (bit > 0)
            {
                out += ',';
            }

            const uint8_t relay = Relays595.getRelayForOutput(chip, bit);
            const bool level = Relays595.getBit(chip, bit);
            const std::string label = (relay > 0) ? ("RELAY" + std::to_string(relay)) : "-";

            appendPin(out, PIN_NAME_595[bit], bit, level, label, "relay");
        }

        out += "]}";
    }

    out += "]}";

    // ===================== LEDs de estado (GPIO directos) =====================
    const StatusLedsConfig& statusConfig = statusLedsGetConfig();

    out += ",\"statusLeds\":[";

    struct { const char* name; uint8_t pin; } statusLeds[] =
    {
        { "POWER", statusConfig.pinPower },
        { "WIFI",  statusConfig.pinWifi },
        { "OTA",   statusConfig.pinOta }
    };

    for (size_t i = 0; i < sizeof(statusLeds) / sizeof(statusLeds[0]); ++i)
    {
        const bool level = gpio_get_level(static_cast<gpio_num_t>(statusLeds[i].pin)) != 0;

        if (i > 0)
        {
            out += ',';
        }

        out += "{\"name\":\"";
        out += statusLeds[i].name;
        out += "\",\"gpio\":";
        out += std::to_string(statusLeds[i].pin);
        out += ",\"level\":";
        out += level ? "1" : "0";
        out += ",\"volts\":";
        out += level ? HW_VOLTS_HIGH : "0";
        out += "}";
    }

    out += "]";
    out += "}";

    return out;
}

#endif // CONFIG_COMPILE_WITH_NETWORK
