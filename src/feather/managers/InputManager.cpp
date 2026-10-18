#include "InputManager.hpp"

#include "../../debug/Logger.hpp"
#include "../../feather/Feather.hpp"
#include "../../feather/misc/Misc.hpp"

void InputManager::onNewInput(wl_listener* listener, void* data) {
    wlr_input_device* device = static_cast<wlr_input_device*>(data);

    switch (device->type) {
        case WLR_INPUT_DEVICE_KEYBOARD:
            g_Feather->m_InputManager->handleNewKeyboard(device);
            break;

        case WLR_INPUT_DEVICE_POINTER:
            g_Feather->m_InputManager->handleNewPointer(device);
            break;

        default:
            Logger::log(LogLevel::INFO, "--- New Input Device (%d): %s ---", device->type, device->name);
            break;
    }

    g_Feather->m_InputManager->updateCaps();
}

void InputManager::updateCaps() { // todo: make this better in future
    uint32_t caps = 0;

    if (!m_pointers.empty()) {
        caps |= WL_SEAT_CAPABILITY_POINTER;
    }

    if (!m_keyboards.empty()) {
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    }

    wlr_seat_set_capabilities(g_Feather->m_seat, caps);
}

void InputManager::cleanup() {
    m_pointers.clear();
    m_keyboards.clear();

    destroyKeyboardGroup();
}

void InputManager::applyKeyboardConfig(Keyboard* keyboard, DeviceRuleConfig* config) {
    const std::string rules       = config && !config->m_rules.empty() ? config->m_rules : g_Feather->m_ConfigManager->getString("input.keyboard.rules");
    const std::string model       = config && !config->m_model.empty() ? config->m_model : g_Feather->m_ConfigManager->getString("input.keyboard.model");
    const std::string layout      = config && !config->m_layout.empty() ? config->m_layout : g_Feather->m_ConfigManager->getString("input.keyboard.layout");
    const std::string variant     = config && !config->m_variant.empty() ? config->m_variant : g_Feather->m_ConfigManager->getString("input.keyboard.variant");
    const std::string options     = config && !config->m_options.empty() ? config->m_options : g_Feather->m_ConfigManager->getString("input.keyboard.options");

    const int32_t     repeatRate  = config && config->m_repeatRate != g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_rate") ? config->m_repeatRate : g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_rate");
    const int32_t     repeatDelay = config && config->m_repeatDelay != g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_delay") ? config->m_repeatDelay : g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_delay");

    xkb_rule_names names = {
        .rules   = rules.c_str(),
        .model   = model.c_str(),
        .layout  = layout.c_str(),
        .variant = variant.c_str(),
        .options = options.c_str(),
    };

    xkb_context* context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);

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

        keymap = xkb_keymap_new_from_names(context, &fallbackNames, XKB_KEYMAP_COMPILE_NO_FLAGS);
    }

    wlr_keyboard_set_keymap(keyboard->m_wlrKeyboard, keymap);

    xkb_keymap_unref(keymap);
    xkb_context_unref(context);

    wlr_keyboard_set_repeat_info(keyboard->m_wlrKeyboard, repeatRate, repeatDelay);
}

void InputManager::handleNewKeyboard(wlr_input_device* device) {
    wlr_keyboard*     keyboard = wlr_keyboard_from_input_device(device);

    DeviceRuleConfig* rule     = g_Feather->m_ConfigManager->getDeviceRuleConfig(keyboard->base.name);

    if (rule) {
        m_keyboards.emplace(m_keyboards.begin(), std::make_unique<Keyboard>(device, rule));
        return;
    }

    addWlrKeyboardToGroup(keyboard);
}

void InputManager::handleNewPointer(wlr_input_device* device) {
    m_pointers.emplace(m_pointers.begin(), std::make_unique<Pointer>(device));
}

void InputManager::createKeyboardGroup() {
    m_keyboardGroup                   = std::make_unique<KeyboardGroup>();

    m_keyboardGroup->m_wlrGroup       = wlr_keyboard_group_create();
    m_keyboardGroup->m_wlrGroup->data = m_keyboardGroup->m_wlrGroup;
    m_keyboardGroup->m_keyboard       = m_keyboards.emplace(m_keyboards.begin(), std::make_unique<Keyboard>(&m_keyboardGroup->m_wlrGroup->keyboard.base))->get();
}

void InputManager::destroyKeyboardGroup() {
    g_Feather->removeFromVector(m_keyboards, m_keyboardGroup->m_keyboard);
    wlr_keyboard_group_destroy(m_keyboardGroup->m_wlrGroup);

    m_keyboardGroup = nullptr;
}

void InputManager::addWlrKeyboardToGroup(wlr_keyboard* keyboard) {
    wlr_keyboard_set_keymap(keyboard, m_keyboardGroup->m_keyboard->m_wlrKeyboard->keymap);
    wlr_keyboard_group_add_keyboard(m_keyboardGroup->m_wlrGroup, keyboard);
}

void InputManager::onRequestCursor(wl_listener* listener, void* data) {
    wlr_seat_pointer_request_set_cursor_event* event          = static_cast<wlr_seat_pointer_request_set_cursor_event*>(data);

    wlr_seat_client*                           focused_client = g_Feather->m_seat->pointer_state.focused_client;

    if (focused_client == event->seat_client) {
        wlr_cursor_set_surface(g_Feather->m_cursor, event->surface, event->hotspot_x, event->hotspot_y);
    }
}

void InputManager::onPointerFocusChange(wl_listener* listener, void* data) {
    wlr_seat_pointer_focus_change_event* event = static_cast<wlr_seat_pointer_focus_change_event*>(data);

    if (event->new_surface == nullptr) {
        wlr_cursor_set_xcursor(g_Feather->m_cursor, g_Feather->m_xcursorManager, "default");
    }
}

void InputManager::onRequestSetSelection(wl_listener* listener, void* data) {
    wlr_seat_request_set_selection_event* event = static_cast<wlr_seat_request_set_selection_event*>(data);

    wlr_seat_set_selection(g_Feather->m_seat, event->source, event->serial);
}

void InputManager::onCursorMotion(wl_listener* listener, void* data) {
    wlr_pointer_motion_event* event = static_cast<wlr_pointer_motion_event*>(data);

    wlr_cursor_move(g_Feather->m_cursor, &event->pointer->base, event->delta_x, event->delta_y);

    g_Feather->m_InputManager->processCursorMotion(event->time_msec);
}

void InputManager::onCursorMotionAbsolute(wl_listener* listener, void* data) {
    wlr_pointer_motion_absolute_event* event = static_cast<wlr_pointer_motion_absolute_event*>(data);

    wlr_cursor_warp_absolute(g_Feather->m_cursor, &event->pointer->base, event->x, event->y);

    g_Feather->m_InputManager->processCursorMotion(event->time_msec);
}

void InputManager::onCursorButton(wl_listener*, void* data) {
    wlr_pointer_button_event* event = static_cast<wlr_pointer_button_event*>(data);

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

void InputManager::onCursorAxis(wl_listener*, void* data) {
    wlr_pointer_axis_event* event = static_cast<wlr_pointer_axis_event*>(data);

    wlr_seat_pointer_notify_axis(g_Feather->m_seat, event->time_msec, event->orientation, event->delta, event->delta_discrete, event->source, event->relative_direction);
}

void InputManager::onCursorFrame(wl_listener*, void* data) {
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