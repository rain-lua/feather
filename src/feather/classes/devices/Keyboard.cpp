#include "Keyboard.hpp"

#include "../../../debug/Logger.hpp"
#include "../../Feather.hpp"
#include "../../misc/Misc.hpp"

void Keyboard::init(wlr_input_device* device, DeviceRuleConfig* rule, bool standalone) {
    Logger::log(LogLevel::INFO, "--- New Keyboard Connected: %s ---", device->name);

    m_standalone  = standalone;
    m_name        = device->name;

    m_wlrKeyboard = wlr_keyboard_from_input_device(device);

    g_Feather->m_InputManager->applyKeyboardConfig(this, rule);

    m_modifiers.connect(&m_wlrKeyboard->events.modifiers, this, &Keyboard::onMods);
    m_key.connect(&m_wlrKeyboard->events.key, this, &Keyboard::onKey);
    m_destroy.connect(&device->events.destroy, this, &Keyboard::onDestroy);

    wlr_seat_set_keyboard(g_Feather->m_seat, m_wlrKeyboard);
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

    Logger::log(LogLevel::INFO, "--- Keyboard %s Disconnected ---", keyboard->m_name.c_str());

    keyboard->m_modifiers.disconnect();
    keyboard->m_key.disconnect();
    keyboard->m_destroy.disconnect();

    g_Feather->removeFromVector(g_Feather->m_InputManager->m_keyboards, keyboard);
}

KeyboardGroup::KeyboardGroup() {
    m_wlrGroup = wlr_keyboard_group_create();

    if (!m_wlrGroup) {
        return;
    }

    m_wlrGroup->data = this;

    m_keyboard       = std::make_unique<Keyboard>(&m_wlrGroup->keyboard.base, nullptr, false);
}

KeyboardGroup::~KeyboardGroup() {
    m_keyboard = nullptr;

    wlr_keyboard_group_destroy(m_wlrGroup);
}

void KeyboardGroup::add(wlr_keyboard* keyboard) {
    if (!keyboard || !m_wlrGroup || std::find(m_wlrKeyboards.begin(), m_wlrKeyboards.end(), keyboard) != m_wlrKeyboards.end()) {
        return;
    }

    wlr_keyboard_set_keymap(keyboard, m_keyboard->m_wlrKeyboard->keymap);
    wlr_keyboard_set_repeat_info(keyboard, m_keyboard->m_repeatRate, m_keyboard->m_repeatDelay);

    wlr_keyboard_group_add_keyboard(m_wlrGroup, keyboard);

    m_wlrKeyboards.push_back(keyboard);
}

void KeyboardGroup::remove(wlr_keyboard* keyboard) {
    if (!keyboard || !m_wlrGroup || std::find(m_wlrKeyboards.begin(), m_wlrKeyboards.end(), keyboard) == m_wlrKeyboards.end()) {
        return;
    }

    wlr_keyboard_group_remove_keyboard(m_wlrGroup, keyboard);

    std::erase(m_wlrKeyboards, keyboard);
}