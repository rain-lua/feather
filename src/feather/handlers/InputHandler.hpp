#pragma once

#include "../../config/ConfigManager.hpp"
#include "../../include/Defines.hpp"

enum CursorMode {
    CURSOR_PASSTHROUGH,
    CURSOR_MOVE,
    CURSOR_RESIZE,
};

class InputHandler {
  public:
    void        handleNewKeyboard(wlr_input_device* device);
    void        handleNewPointer(wlr_input_device* device);

    void        applyKeyboardConfig(wlr_keyboard* wlrKeyboard, DeviceRuleConfig* config = nullptr);

    void        updateCaps();

    bool        handleKeybinding(xkb_keysym_t sym, uint32_t mods);

    void        processCursorMotion(uint32_t time);
    void        resetCursorMode();

    static void onNewInput(wl_listener* listener, void* data);
    static void onCursorMotion(wl_listener* listener, void* data);
    static void onCursorMotionAbsolute(wl_listener* listener, void* data);
    static void onCursorButton(wl_listener* listener, void* data);
    static void onCursorAxis(wl_listener* listener, void* data);
    static void onCursorFrame(wl_listener* listener, void* data);

    static void onRequestCursor(wl_listener* listener, void* data);
    static void onPointerFocusChange(wl_listener* listener, void* data);
    static void onRequestSetSelection(wl_listener* listener, void* data);
};