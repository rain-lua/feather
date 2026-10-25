#include "InputManager.hpp"

#include "../../debug/Logger.hpp"
#include "../../feather/Feather.hpp"
#include "../../feather/misc/Misc.hpp"

void InputManager::onNewInput(wlr_input_device* device) {
    switch (device->type) {
        case WLR_INPUT_DEVICE_KEYBOARD:
            g_Feather->m_InputManager->newKeyboard(device);
            break;

        case WLR_INPUT_DEVICE_POINTER:
            g_Feather->m_InputManager->newPointer(device);
            break;

        default:
            Logger::log(LogLevel::INFO, "--- New Input Device (%d): %s ---", device->type, device->name);
            break;
    }

    g_Feather->m_InputManager->updateCaps();
}

void InputManager::clearVecs() {
    m_pointers.clear();
    m_keyboards.clear();
}

void InputManager::destroyKeyboardGroup() {
    m_keyboardGroup = nullptr;
}

void InputManager::updateCaps() { // todo: make this better in future
    uint32_t caps = 0;

    if (!m_pointers.empty()) {
        caps |= WL_SEAT_CAPABILITY_POINTER;
    }

    if (m_keyboardGroup->m_keyboard || !m_keyboards.empty()) {
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    }

    wlr_seat_set_capabilities(g_Feather->m_seat, caps);
}

void InputManager::reapplyKeyboards() {
    const std::vector<wlr_keyboard*> groupedKeyboards = m_keyboardGroup->m_wlrKeyboards;

    for (wlr_keyboard* wlrKeyboard : groupedKeyboards) {
        DeviceRuleConfig* rule = g_Feather->m_ConfigManager->getDeviceRuleConfig(wlrKeyboard->base.name);

        if (!rule) {
            continue;
        }

        // keyboardGroup managed but wants standalone

        m_keyboardGroup->remove(wlrKeyboard);

        m_keyboards.emplace(m_keyboards.begin(), std::make_unique<Keyboard>(&wlrKeyboard->base, rule));
    }

    std::vector<Keyboard*> keyboardsToGroup;

    for (const std::unique_ptr<Keyboard>& keyboard : m_keyboards) {
        DeviceRuleConfig* rule = g_Feather->m_ConfigManager->getDeviceRuleConfig(keyboard->m_wlrKeyboard->base.name);

        if (keyboard->m_standalone) {
            if (rule) {
                applyKeyboardConfig(keyboard.get(), rule);
            } else {
                keyboardsToGroup.push_back(keyboard.get());
            }
        }
    }

    for (Keyboard* keyboard : keyboardsToGroup) {
        // standalone, wants kb group

        m_keyboardGroup->add(keyboard->m_wlrKeyboard);

        g_Feather->removeFromVector(m_keyboards, keyboard);
    }

    applyKeyboardConfig(m_keyboardGroup->m_keyboard.get());

    for (wlr_keyboard* keyboard : m_keyboardGroup->m_wlrKeyboards) {
        if (!wlr_keyboard_keymaps_match(keyboard->keymap, m_keyboardGroup->m_keyboard->m_wlrKeyboard->keymap)) {
            wlr_keyboard_set_keymap(keyboard, m_keyboardGroup->m_keyboard->m_wlrKeyboard->keymap);
        }

        if (keyboard->repeat_info.rate != m_keyboardGroup->m_keyboard->m_repeatRate || keyboard->repeat_info.delay != m_keyboardGroup->m_keyboard->m_repeatDelay) {
            wlr_keyboard_set_repeat_info(keyboard, m_keyboardGroup->m_keyboard->m_repeatRate, m_keyboardGroup->m_keyboard->m_repeatDelay);
        }
    }
}

void InputManager::applyKeyboardConfig(Keyboard* keyboard, DeviceRuleConfig* config) {
    const std::string rules       = config && !config->m_rules.empty() ? config->m_rules : g_Feather->m_ConfigManager->getString("input.keyboard.rules");
    const std::string model       = config && !config->m_model.empty() ? config->m_model : g_Feather->m_ConfigManager->getString("input.keyboard.model");
    const std::string layout      = config && !config->m_layout.empty() ? config->m_layout : g_Feather->m_ConfigManager->getString("input.keyboard.layout");
    const std::string variant     = config && !config->m_variant.empty() ? config->m_variant : g_Feather->m_ConfigManager->getString("input.keyboard.variant");
    const std::string options     = config && !config->m_options.empty() ? config->m_options : g_Feather->m_ConfigManager->getString("input.keyboard.options");

    const int         repeatRate  = config ? config->m_repeatRate : g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_rate");
    const int         repeatDelay = config ? config->m_repeatDelay : g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_delay");

    const bool        standalone = config ? true : false;

    const bool        unchanged = keyboard->m_rules == rules && keyboard->m_model == model && keyboard->m_layout == layout && keyboard->m_variant == variant &&
                                  keyboard->m_options == options && keyboard->m_repeatRate == repeatRate && keyboard->m_repeatDelay == repeatDelay && keyboard->m_standalone == standalone;

    // nothing changed so let's return early
    if (unchanged) {
        return;
    }

    xkb_rule_names names = {
        .rules   = rules.c_str(),
        .model   = model.c_str(),
        .layout  = layout.c_str(),
        .variant = variant.c_str(),
        .options = options.c_str(),
    };

    keyboard->m_rules       = rules;
    keyboard->m_model       = model;
    keyboard->m_layout      = layout;
    keyboard->m_variant     = variant;
    keyboard->m_options     = options;

    keyboard->m_repeatRate  = repeatRate;
    keyboard->m_repeatDelay = repeatDelay;

    keyboard->m_standalone = standalone;

    xkb_context* context    = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

    if (!context) {
        Logger::log(LogLevel::ERROR, "xkb context missing!");
        return;
    }

    xkb_keymap* keymap = xkb_keymap_new_from_names(context, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);

    if (!keymap) {
        Logger::log(LogLevel::ERROR, "Invalid xkb keymap! falling back to defaults..");

        const std::string    fallbackRules   = g_Feather->m_ConfigManager->getDefaultString("input.keyboard.rules");
        const std::string    fallbackModel   = g_Feather->m_ConfigManager->getDefaultString("input.keyboard.model");
        const std::string    fallbackLayout  = g_Feather->m_ConfigManager->getDefaultString("input.keyboard.layout");
        const std::string    fallbackVariant = g_Feather->m_ConfigManager->getDefaultString("input.keyboard.variant");
        const std::string    fallbackOptions = g_Feather->m_ConfigManager->getDefaultString("input.keyboard.options");

        const xkb_rule_names fallbackNames   = {
            .rules   = fallbackRules.c_str(),
            .model   = fallbackModel.c_str(),
            .layout  = fallbackLayout.c_str(),
            .variant = fallbackVariant.c_str(),
            .options = fallbackOptions.c_str(),
        };

        keyboard->m_rules   = fallbackRules;
        keyboard->m_model   = fallbackModel;
        keyboard->m_layout  = fallbackLayout;
        keyboard->m_variant = fallbackVariant;
        keyboard->m_options = fallbackOptions;

        keymap              = xkb_keymap_new_from_names(context, &fallbackNames, XKB_KEYMAP_COMPILE_NO_FLAGS);
    }

    wlr_keyboard_set_keymap(keyboard->m_wlrKeyboard, keymap);

    xkb_keymap_unref(keymap);
    xkb_context_unref(context);

    wlr_keyboard_set_repeat_info(keyboard->m_wlrKeyboard, repeatRate, repeatDelay);
}

void InputManager::newKeyboard(wlr_input_device* device) {
    wlr_keyboard*     wlrKeyboard = wlr_keyboard_from_input_device(device);

    DeviceRuleConfig* rule        = g_Feather->m_ConfigManager->getDeviceRuleConfig(wlrKeyboard->base.name);

    if (rule) {
        m_keyboards.emplace(m_keyboards.begin(), std::make_unique<Keyboard>(device, rule))->get();
        return;
    }

    m_keyboardGroup->add(wlrKeyboard);
}

void InputManager::newPointer(wlr_input_device* device) {
    m_pointers.emplace(m_pointers.begin(), std::make_unique<Pointer>(device));
}

void InputManager::newKeyboardGroup() {
    m_keyboardGroup = std::make_unique<KeyboardGroup>();
}

void InputManager::onRequestCursor(wlr_seat_pointer_request_set_cursor_event* event) {
    wlr_seat_client* focused_client = g_Feather->m_seat->pointer_state.focused_client;

    if (focused_client == event->seat_client) {
        wlr_cursor_set_surface(g_Feather->m_cursor, event->surface, event->hotspot_x, event->hotspot_y);
    }
}

void InputManager::onPointerFocusChange(wlr_seat_pointer_focus_change_event* event) {
    if (event->new_surface == nullptr) {
        wlr_cursor_set_xcursor(g_Feather->m_cursor, g_Feather->m_xcursorManager, "default");
    }
}

void InputManager::onRequestSetSelection(wlr_seat_request_set_selection_event* event) {
    wlr_seat_set_selection(g_Feather->m_seat, event->source, event->serial);
}

void InputManager::onCursorMotion(wlr_pointer_motion_event* event) {
    wlr_cursor_move(g_Feather->m_cursor, &event->pointer->base, event->delta_x, event->delta_y);

    g_Feather->m_InputManager->processCursorMotion(event->time_msec);
}

void InputManager::onCursorMotionAbs(wlr_pointer_motion_absolute_event* event) {
    wlr_cursor_warp_absolute(g_Feather->m_cursor, &event->pointer->base, event->x, event->y);

    g_Feather->m_InputManager->processCursorMotion(event->time_msec);
}

void InputManager::onCursorButton(wlr_pointer_button_event* event) {
    wlr_seat_pointer_notify_button(g_Feather->m_seat, event->time_msec, event->button, event->state);

    if (event->state == WL_POINTER_BUTTON_STATE_RELEASED) {
        g_Feather->m_InputManager->resetCursorMode();
    } else {
        double       sx;
        double       sy;

        wlr_surface* surface = nullptr;

        Window*      window  = g_Feather->findWindowAt(g_Feather->m_cursor->x, g_Feather->m_cursor->y, &surface, &sx, &sy);

        g_Feather->focusWindow(window);
    }
}

void InputManager::onCursorAxis(wlr_pointer_axis_event* event) {
    wlr_seat_pointer_notify_axis(g_Feather->m_seat, event->time_msec, event->orientation, event->delta, event->delta_discrete, event->source,
                                 event->relative_direction);
}

void InputManager::onCursorFrame() {
    wlr_seat_pointer_notify_frame(g_Feather->m_seat);
}

bool InputManager::handleKeybinding(xkb_keysym_t sym, uint32_t mods) {
    const bool super = mods & WLR_MODIFIER_LOGO;

    if (super) {
        switch (sym) {
            case XKB_KEY_q:
                g_Feather->m_ConfigManager->execProc("kitty");
                return true;

            case XKB_KEY_c:
                g_Feather->closeWindow(g_Feather->m_focusedWindow);
                return true;

            case XKB_KEY_Escape:
                g_Feather->stop();
                return true;

            case XKB_KEY_r:
                g_Feather->m_ConfigManager->reload();
                return true;

            default:
                break;
        }
    }

    return false;
}

void InputManager::resetCursorMode() {
    m_cursorMode = CURSOR_PASSTHROUGH;
}

void InputManager::processCursorMotion(uint32_t time) {
    if (m_cursorMode == CURSOR_MOVE) {
        return;
    }

    if (m_cursorMode == CURSOR_RESIZE) {
        return;
    }

    double          sx;
    double          sy;

    wlr_seat*       seat    = g_Feather->m_seat;
    wlr_surface*    surface = nullptr;

    wlr_scene_node* node    = wlr_scene_node_at(&g_Feather->m_scene->tree.node, g_Feather->m_cursor->x, g_Feather->m_cursor->y, &sx, &sy);

    if (!node) {
        wlr_cursor_set_xcursor(g_Feather->m_cursor, g_Feather->m_xcursorManager, "default");
    }

    if (node && node->type == WLR_SCENE_NODE_BUFFER) {
        wlr_scene_buffer*  scene_buffer  = wlr_scene_buffer_from_node(node);

        wlr_scene_surface* scene_surface = wlr_scene_surface_try_from_buffer(scene_buffer);

        if (scene_surface) {
            surface = scene_surface->surface;
        }
    }

    if (surface) {
        wlr_seat_pointer_notify_enter(seat, surface, sx, sy);

        wlr_seat_pointer_notify_motion(seat, time, sx, sy);
    } else {
        wlr_seat_pointer_clear_focus(seat);
    }
}