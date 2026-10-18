#include "Keyboard.hpp"

#include "../../../debug/Logger.hpp"
#include "../../Feather.hpp"
#include "../../misc/Misc.hpp"

Keyboard::Keyboard(wlr_input_device* device, DeviceRuleConfig* rule) {
    Logger::log(LogLevel::INFO, "--- New Keyboard Connected: %s ---", device->name);

    m_wlrKeyboard = wlr_keyboard_from_input_device(device);

    g_Feather->m_InputManager->applyKeyboardConfig(this, rule);

    m_modifiers.connect(&m_wlrKeyboard->events.modifiers, this, &Keyboard::onMods);
    m_key.connect(&m_wlrKeyboard->events.key, this, &Keyboard::onKey);
    m_destroy.connect(&device->events.destroy, this, &Keyboard::onDestroy);

    wlr_seat_set_keyboard(g_Feather->m_seat, m_wlrKeyboard);
}

Keyboard::~Keyboard() {
    Logger::log(LogLevel::INFO, "--- Keyboard %s Disconnected ---", m_wlrKeyboard->base.name);

    m_destroy.disconnect();
    m_key.disconnect();
    m_modifiers.disconnect();
}

void Keyboard::onMods(void* owner, void* data) {
    Keyboard* keyboard = static_cast<Keyboard*>(owner);

    wlr_seat_set_keyboard(g_Feather->m_seat, keyboard->m_wlrKeyboard);

    wlr_seat_keyboard_notify_modifiers(g_Feather->m_seat, &keyboard->m_wlrKeyboard->modifiers);
}

void Keyboard::onKey(void* owner, void* data) {
    Keyboard*               keyboard = static_cast<Keyboard*>(owner);
    wlr_keyboard_key_event* event    = static_cast<wlr_keyboard_key_event*>(data);

    wlr_seat*               seat     = g_Feather->m_seat;
    uint32_t                keycode  = event->keycode + 8;

    const xkb_keysym_t*     syms;

    int                     nsyms   = xkb_state_key_get_syms(keyboard->m_wlrKeyboard->xkb_state, keycode, &syms);
    uint32_t                mods    = wlr_keyboard_get_modifiers(keyboard->m_wlrKeyboard);

    bool                    handled = false;

    if (event->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        for (int i = 0; i < nsyms; i++) {
            if (!handled) {
                handled = g_Feather->m_InputManager->handleKeybinding(syms[i], mods);
            }

            if (handled) {
                break;
            }
        }
    }

    if (!handled) {
        wlr_seat_set_keyboard(seat, keyboard->m_wlrKeyboard);

        wlr_seat_keyboard_notify_key(seat, event->time_msec, event->keycode, event->state);
    }
}

void Keyboard::onDestroy(void* owner, void* data) {
    Keyboard* keyboard = static_cast<Keyboard*>(owner);

    g_Feather->removeFromVector(g_Feather->m_InputManager->m_keyboards, keyboard);
}