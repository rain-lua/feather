#include "KeyboardGroup.hpp"
#include "../../debug/Logger.hpp"
#include "../Feather.hpp"
#include "../misc/Misc.hpp"

KeyboardGroup::KeyboardGroup() {
    m_wlrGroup       = wlr_keyboard_group_create();
    m_wlrGroup->data = m_wlrGroup;
    m_wlrKeyboard    = &m_wlrGroup->keyboard;

    g_Feather->m_InputHandler->applyKeyboardConfig(m_wlrKeyboard);

    m_modifiers.connect(&m_wlrKeyboard->events.modifiers, this, &KeyboardGroup::onMods);
    m_key.connect(&m_wlrKeyboard->events.key, this, &KeyboardGroup::onKey);

    wlr_seat_set_keyboard(g_Feather->m_seat, m_wlrKeyboard);
}

KeyboardGroup::~KeyboardGroup() {
    Logger::log(LogLevel::INFO, "--- Keyboard %s Disconnected ---", m_wlrKeyboard->base.name); // "--- Keyboard wlr_keyboard_group Disconnected ---"

    m_key.disconnect();
    m_modifiers.disconnect();

    wlr_keyboard_group_destroy(m_wlrGroup);
}

void KeyboardGroup::onMods(void* owner, void* data) {
    KeyboardGroup* keyboardGroup = static_cast<KeyboardGroup*>(owner);

    wlr_seat_set_keyboard(g_Feather->m_seat, keyboardGroup->m_wlrKeyboard);

    wlr_seat_keyboard_notify_modifiers(g_Feather->m_seat, &keyboardGroup->m_wlrKeyboard->modifiers);
}

void KeyboardGroup::onKey(void* owner, void* data) {
    KeyboardGroup*          keyboardGroup = static_cast<KeyboardGroup*>(owner);

    wlr_keyboard_key_event* event         = static_cast<wlr_keyboard_key_event*>(data);

    wlr_seat*               seat          = g_Feather->m_seat;
    uint32_t                keycode       = event->keycode + 8;

    const xkb_keysym_t*     syms;

    int                     nsyms   = xkb_state_key_get_syms(keyboardGroup->m_wlrKeyboard->xkb_state, keycode, &syms);
    uint32_t                mods    = wlr_keyboard_get_modifiers(keyboardGroup->m_wlrKeyboard);

    bool                    handled = false;

    if (event->state == WL_KEYBOARD_KEY_STATE_PRESSED) {
        for (int i = 0; i < nsyms; i++) {
            if (!handled) {
                handled = g_Feather->m_InputHandler->handleKeybinding(syms[i], mods);
            }

            if (handled) {
                break;
            }
        }
    }

    if (!handled) {
        wlr_seat_set_keyboard(seat, keyboardGroup->m_wlrKeyboard);
        wlr_seat_keyboard_notify_key(seat, event->time_msec, event->keycode, event->state);
    }
}