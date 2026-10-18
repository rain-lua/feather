#pragma once

#include "../../config/ConfigManager.hpp"
#include "../../include/Defines.hpp"

#include "../classes/devices/Keyboard.hpp"
#include "../classes/devices/Pointer.hpp"

enum CursorMode {
    CURSOR_PASSTHROUGH,
    CURSOR_MOVE,
    CURSOR_RESIZE,
};

class KeyboardGroup {
  public:
    wlr_keyboard_group* m_wlrGroup;
    Keyboard*           m_keyboard;
};

class InputManager {
  public:
    std::unique_ptr<KeyboardGroup>         m_keyboardGroup;

    CursorMode                             m_cursorMode;

    std::vector<std::unique_ptr<Pointer>>  m_pointers;
    std::vector<std::unique_ptr<Keyboard>> m_keyboards;

    void                                   cleanup();

    void                                   handleNewKeyboard(wlr_input_device* device);
    void                                   handleNewPointer(wlr_input_device* device);

    void                                   createKeyboardGroup();
    void                                   destroyKeyboardGroup();

    void                                   addWlrKeyboardToGroup(wlr_keyboard* keyboard);

    void                                   applyKeyboardConfig(Keyboard* keyboard, DeviceRuleConfig* config = nullptr);

    void                                   updateCaps();

    bool                                   handleKeybinding(xkb_keysym_t sym, uint32_t mods);

    void                                   processCursorMotion(uint32_t time);
    void                                   resetCursorMode();

    static void                            onNewInput(wl_listener* listener, void* data);
    static void                            onCursorMotion(wl_listener* listener, void* data);
    static void                            onCursorMotionAbsolute(wl_listener* listener, void* data);
    static void                            onCursorButton(wl_listener* listener, void* data);
    static void                            onCursorAxis(wl_listener* listener, void* data);
    static void                            onCursorFrame(wl_listener* listener, void* data);

    static void                            onRequestCursor(wl_listener* listener, void* data);
    static void                            onPointerFocusChange(wl_listener* listener, void* data);
    static void                            onRequestSetSelection(wl_listener* listener, void* data);
};