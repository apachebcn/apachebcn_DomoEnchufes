/**
 * @author      Pedro Reina Rojas
 * @email       apachebcn@gmail.com
 * @date        2025-11-14
 * @license     MIT License
 *
 * @details
 * Este fichero forma parte del proyecto 'DomoEnchufes' basado en ESP32 con ESP-IDF.
 * El contenido puede ser modificado y reutilizado libremente bajo los términos de la licencia MIT.
 */
#include "CONFIG.h"

#include "./shiftbus_actions.h"
#include "./shiftbus_define.h"
#include "../shiftbus.h"
#include "print_uart/print_uart.h"
#include "print_uart/custom/levels.h"
#include "relays595/relays595.h"
#include "config_var/config_var.h"
#include "beeper/custom/beeper_define.h"


static void beepButtonAction(bool doubleBeep)
{
    if (ConfigVar::getValueBoolByName("CFG_BEEP_ON_BUTTON"))
    {
        if (doubleBeep)
        {
            beeperDoubleBeep(BEEP_FREQ_HZ, BEEP_BUTTON_MS);
        }
        else
        {
            beeperBeep(BEEP_FREQ_HZ, BEEP_BUTTON_MS);
        }
    }
}


// Tag de log del botón implicado (así cada mensaje obedece a CFG_LOG_LEVEL_BTN<n>).
static const char* buttonLogTag(const ShiftButtonClass* button)
{
    if (button != nullptr && !button->getLogTag().empty())
    {
        return button->getLogTag().c_str();
    }

    return LOG_TAG_BUTTONS;
}


// Índice 0..SB_RELAY_BUTTON_COUNT-1 del botón en el bus (-1 = no controla relé)
static int plugIndex(const ShiftButtonClass* button)
{
    ShiftBusClass& panel = shiftbusPanel();

    for (size_t i = 0; i < panel.getButtonCount() && i < SB_RELAY_BUTTON_COUNT; ++i)
    {
        if (panel.getButton(i) == button)
        {
            return static_cast<int>(i);
        }
    }

    return -1;
}


// Los botones 1..12 se activan/desactivan con CFG_BUTTONn_ENABLE. Los botones
// sin relé (SWOFF) no tienen configuración y siempre están activos.
static bool buttonEnabled(const ShiftButtonClass* button)
{
    const int index = plugIndex(button);
    if (index < 0)
    {
        return true;
    }

    const std::string name = "CFG_BUTTON" + std::to_string(index + 1) + "_ENABLE";
    return ConfigVar::getValueBoolByName(name.c_str());
}


// Aplica el estado lógico del enchufe al relé y al LED del panel
static void applyPlugState(ShiftButtonClass* button, bool on)
{
    const int index = plugIndex(button);
    if (index < 0)
    {
        return;
    }

    button->setStateOn(on);

    Relays595.setRelay(static_cast<uint8_t>(index + 1), on);
    panelLeds().set(static_cast<uint8_t>(index + 1), on);

    shiftbusPlugNoteState(static_cast<uint8_t>(index + 1), on);

    button->noteStateChange(on);
}


bool shiftbusTogglePlug(ShiftButtonClass* button, const char* origin)
{
    if (button == nullptr || !buttonEnabled(button))
    {
        return false;
    }

    const bool turningOn = !button->getStateOn();

    // Anti-chattering solo al reencender: apagar nunca se bloquea.
    if (turningOn && !button->isTurnOnAllowed())
    {
        printUartW(buttonLogTag(button), "%s: encendido ignorado (%s), retardo de %d ms tras el apagado",
                   button->getName().c_str(), origin, SHIFTBUS_MIN_SWITCH_MS);
        return false;
    }

    applyPlugState(button, turningOn);
    return true;
}


bool shiftbusSetPlug(ShiftButtonClass* button, bool on, const char* origin)
{
    if (button == nullptr || !buttonEnabled(button))
    {
        return false;
    }

    if (button->getStateOn() == on)
    {
        return true;
    }

    if (on && !button->isTurnOnAllowed())
    {
        printUartW(buttonLogTag(button), "%s: encendido ignorado (%s), retardo de %d ms tras el apagado",
                   button->getName().c_str(), origin, SHIFTBUS_MIN_SWITCH_MS);
        return false;
    }

    applyPlugState(button, on);
    return true;
}


bool shiftbusLongPressPlug(ShiftButtonClass* button, const char* origin)
{
    const int index = plugIndex(button);
    if (index < 0 || !buttonEnabled(button))
    {
        return false;
    }

    // CFG_BUTTONn_LONG_PRESS_PROPAGATE: 12 bits, uno por botón (posición 0 = botón 1)
    const int32_t propagateId = 1000 + index * 100 + 20;
    const std::string propagate = ConfigVar::getValueByIdOrUndefined(propagateId);

    bool any = false;

    for (size_t i = 0; i < SB_RELAY_BUTTON_COUNT && i < propagate.size(); ++i)
    {
        if (propagate[i] != '1')
        {
            continue;
        }

        ShiftButtonClass* target = shiftbusPanel().getButton(i);

        // La pulsación larga solo enciende: si el propio botón pulsado está en
        // su máscara y apagado, también se enciende (nunca se apaga)
        if (target == nullptr || !buttonEnabled(target) || target->getStateOn())
        {
            continue;
        }

        // Mismo anti-chattering que el pulsador corto: no reencender antes de tiempo
        if (!target->isTurnOnAllowed())
        {
            printUartD(buttonLogTag(target), "encendido por pulsación larga omitido (retardo de %d ms tras el apagado)",
                       SHIFTBUS_MIN_SWITCH_MS);
            continue;
        }

        applyPlugState(target, true);
        printUartI(buttonLogTag(target), "encendido por pulsación larga de %s (%s)",
                   button->getName().c_str(), origin);
        any = true;
    }

    return any;
}


// Botón APAGAR (SWOFF) con pulsación larga: apaga todos los enchufes menos los
// marcados en CFG_BUTTON_OFF_KEEP_ON (12 bits, uno por enchufe).
static void shiftbusButtonOffAction()
{
    const std::string keepMask = ConfigVar::getValueByName("CFG_BUTTON_OFF_KEEP_ON");

    for (uint8_t i = 0; i < SB_RELAY_BUTTON_COUNT; ++i)
    {
        if (i < keepMask.size() && keepMask[i] == '1')
        {
            continue;
        }

        ShiftButtonClass* button = shiftbusPanel().getButton(i);
        if (button != nullptr && button->getStateOn())
        {
            button->setStateOn(false);
            button->noteStateChange(false);
        }

        Relays595.setRelay(static_cast<uint8_t>(i + 1), false);
        shiftbusPlugNoteState(static_cast<uint8_t>(i + 1), false);
        panelLeds().set(static_cast<uint8_t>(i + 1), false);
    }
}


void button_pressed_action(std::string buttonName)
{
    (void)buttonName;
}


void button_short_closed_action(std::string buttonName)
{
    ShiftBusClass& panel = shiftbusPanel();

    ShiftButtonClass* button = panel.getButtonByName(buttonName);
    if (button == nullptr || !buttonEnabled(button))
    {
        return;
    }

    beepButtonAction(false);

    // SWOFF no controla ningún relé: es el apagado general. Se apaga también
    // la cadena 595 (no solo la alimentación/OE): así al soltar el botón los
    // relés NO vuelven a su estado anterior.
    if (buttonName == BUTTON_SWOFF_NAME)
    {
        shiftbusAllOff();
        printUartI(LOG_TAG_BUTTONS, "SWOFF: todos los relés a OFF");
        return;
    }

    // Cada pulsación conmuta encendido/apagado; el relé n es el botón n
    shiftbusTogglePlug(button, "pulsador");
}


void shiftbusAllOff()
{
    Relays595.allOff();

    for (size_t i = 0; i < shiftbusPanel().getButtonCount() && i < SB_RELAY_BUTTON_COUNT; ++i)
    {
        ShiftButtonClass* button = shiftbusPanel().getButton(i);

        // Apagar siempre está permitido (acción de seguridad), pero se registra
        // el apagado para que no se pueda reencender hasta pasado el mínimo.
        if (button->getStateOn())
        {
            button->setStateOn(false);
            button->noteStateChange(false);
        }

        shiftbusPlugNoteState(static_cast<uint8_t>(i + 1), false);
        panelLeds().set(static_cast<uint8_t>(i + 1), false);
    }
}


void button_short_opened_action(std::string buttonName)
{
}


void button_long_closed_action(std::string buttonName)
{
    ShiftButtonClass* button = shiftbusPanel().getButtonByName(buttonName);
    if (button == nullptr || !buttonEnabled(button))
    {
        return;
    }

    beepButtonAction(true);

    // SWOFF con pulsación larga: apaga todo excepto CFG_BUTTON_OFF_KEEP_ON
    if (buttonName == BUTTON_SWOFF_NAME)
    {
        shiftbusButtonOffAction();
        printUartI(LOG_TAG_BUTTONS, "SWOFF largo: relés a OFF (excepto CFG_BUTTON_OFF_KEEP_ON)");
        return;
    }

    shiftbusLongPressPlug(button, "pulsación larga");
}


void button_long_opened_action(std::string buttonName)
{
}
