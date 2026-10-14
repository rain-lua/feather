#include "InputHandler.hpp"

#include "../../debug/Logger.hpp"
#include "../../feather/Feather.hpp"
#include "../../feather/misc/Misc.hpp"

void InputHandler::onNewInput(wl_listener* listener, void* data) {
    wlr_input_device* device = static_cast<wlr_input_device*>(data);

    switch (device->type) {
        case WLR_INPUT_DEVICE_KEYBOARD:
            Logger::log(LogLevel::INFO, "--- New Keyboard Connected: %s ---", device->name);
            g_Feather->m_InputHandler->handleNewKeyboard(device);
            break;

        case WLR_INPUT_DEVICE_POINTER:
            Logger::log(LogLevel::INFO, "--- New Pointer Connected: %s ---", device->name);
            g_Feather->m_InputHandler->handleNewPointer(device);
            break;

        default:
            Logger::log(LogLevel::INFO, "--- New Input Device (%d): %s ---", device->type, device->name);
            break;
    }

    g_Feather->m_InputHandler->updateCaps();
}

void InputHandler::updateCaps() { // todo: make this better in future
    uint32_t caps = 0;

    if (!g_Feather->m_pointers.empty()) {
        caps |= WL_SEAT_CAPABILITY_POINTER;
    }

    if (g_Feather->m_keyboardGroup->m_wlrKeyboard || !g_Feather->m_keyboards.empty()) {
        caps |= WL_SEAT_CAPABILITY_KEYBOARD;
    }

    wlr_seat_set_capabilities(g_Feather->m_seat, caps);
}

void InputHandler::applyKeyboardConfig(wlr_keyboard* wlrKeyboard, DeviceRuleConfig* config) {
    xkb_rule_names names;
    memset(&names, 0, sizeof(names));

    std::string layout   = config ? config->m_layout : g_Feather->m_ConfigManager->getString("input.keyboard.layout");

    names.layout         = layout.c_str();

    xkb_context* context = xkb_context_new(XKB_CONTEXT_NO_FLAGS);
    xkb_keymap*  keymap  = xkb_keymap_new_from_names(context, &names, XKB_KEYMAP_COMPILE_NO_FLAGS);

    wlr_keyboard_set_keymap(wlrKeyboard, keymap);

    xkb_keymap_unref(keymap);
    xkb_context_unref(context);

    int32_t repeatRate  = config ? config->m_repeatRate : static_cast<int32_t>(g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_rate"));
    int32_t repeatDelay = config ? config->m_repeatDelay : static_cast<int32_t>(g_Feather->m_ConfigManager->getInt("input.keyboard.repeat_delay"));

    wlr_keyboard_set_repeat_info(wlrKeyboard, repeatRate, repeatDelay);
}

void InputHandler::handleNewKeyboard(wlr_input_device* device) {
    wlr_keyboard*     keyboard = wlr_keyboard_from_input_device(device);

    DeviceRuleConfig* rule     = g_Feather->m_ConfigManager->getDeviceRuleConfig(keyboard->base.name);

    if (rule) {
        g_Feather->m_keyboards.emplace(g_Feather->m_keyboards.begin(), std::make_unique<Keyboard>(device, rule));
    } else {
        wlr_keyboard_set_keymap(keyboard, g_Feather->m_keyboardGroup->m_wlrKeyboard->keymap);
        wlr_keyboard_group_add_keyboard(g_Feather->m_keyboardGroup->m_wlrGroup, keyboard);
    }
}

void InputHandler::handleNewPointer(wlr_input_device* device) {
    g_Feather->m_pointers.emplace(g_Feather->m_pointers.begin(), std::make_unique<Pointer>(device));
}

void InputHandler::onRequestCursor(wl_listener* listener, void* data) {
    wlr_seat_pointer_request_set_cursor_event* event          = static_cast<wlr_seat_pointer_request_set_cursor_event*>(data);

    wlr_seat_client*                           focused_client = g_Feather->m_seat->pointer_state.focused_client;

    if (focused_client == event->seat_client) {
        wlr_cursor_set_surface(g_Feather->m_cursor, event->surface, event->hotspot_x, event->hotspot_y);
    }
}

void InputHandler::onPointerFocusChange(wl_listener* listener, void* data) {
    wlr_seat_pointer_focus_change_event* event = static_cast<wlr_seat_pointer_focus_change_event*>(data);

    if (event->new_surface == nullptr) {
        wlr_cursor_set_xcursor(g_Feather->m_cursor, g_Feather->m_xcursorManager, "default");
    }
}

void InputHandler::onRequestSetSelection(wl_listener* listener, void* data) {
    wlr_seat_request_set_selection_event* event = static_cast<wlr_seat_request_set_selection_event*>(data);

    wlr_seat_set_selection(g_Feather->m_seat, event->source, event->serial);
}

void InputHandler::onCursorMotion(wl_listener* listener, void* data) {
    wlr_pointer_motion_event* event = static_cast<wlr_pointer_motion_event*>(data);

    wlr_cursor_move(g_Feather->m_cursor, &event->pointer->base, event->delta_x, event->delta_y);

    g_Feather->m_InputHandler->processCursorMotion(event->time_msec);
}

void InputHandler::onCursorMotionAbsolute(wl_listener* listener, void* data) {
    wlr_pointer_motion_absolute_event* event = static_cast<wlr_pointer_motion_absolute_event*>(data);

    wlr_cursor_warp_absolute(g_Feather->m_cursor, &event->pointer->base, event->x, event->y);

    g_Feather->m_InputHandler->processCursorMotion(event->time_msec);
}

void InputHandler::onCursorButton(wl_listener*, void* data) {
    wlr_pointer_button_event* event = static_cast<wlr_pointer_button_event*>(data);

    wlr_seat_pointer_notify_button(g_Feather->m_seat, event->time_msec, event->button, event->state);

    if (event->state == WL_POINTER_BUTTON_STATE_RELEASED) {
        g_Feather->m_InputHandler->resetCursorMode();
    } else {
        double       sx;
        double       sy;

        wlr_surface* surface = nullptr;

        Window*      window  = g_Feather->findWindowAt(g_Feather->m_cursor->x, g_Feather->m_cursor->y, &surface, &sx, &sy);

        g_Feather->focusWindow(window);
    }
}

void InputHandler::onCursorAxis(wl_listener*, void* data) {
    wlr_pointer_axis_event* event = static_cast<wlr_pointer_axis_event*>(data);

    wlr_seat_pointer_notify_axis(g_Feather->m_seat, event->time_msec, event->orientation, event->delta, event->delta_discrete, event->source, event->relative_direction);
}

void InputHandler::onCursorFrame(wl_listener*, void* data) {
    wlr_seat_pointer_notify_frame(g_Feather->m_seat);
}

bool InputHandler::handleKeybinding(xkb_keysym_t sym, uint32_t mods) {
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

            default:
                break;
        }
    }

    return false;
}

void InputHandler::resetCursorMode() {
    g_Feather->m_cursorMode = CURSOR_PASSTHROUGH;
}

void InputHandler::processCursorMotion(uint32_t time) {
    if (g_Feather->m_cursorMode == CURSOR_MOVE) {
        return;
    }

    if (g_Feather->m_cursorMode == CURSOR_RESIZE) {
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