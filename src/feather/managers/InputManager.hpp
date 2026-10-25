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

class InputManager {
  public:
    // ----------------------------------------------------

    std::unique_ptr<KeyboardGroup>         m_keyboardGroup;

    CursorMode                             m_cursorMode;

    std::vector<std::unique_ptr<Pointer>>  m_pointers;
    std::vector<std::unique_ptr<Keyboard>> m_keyboards;

    // ----------------------------------------------------

    void                                   clearVecs();
    void                                   destroyKeyboardGroup();

    void                                   newKeyboard(wlr_input_device* device);
    void                                   newPointer(wlr_input_device* device);

    void                                   newKeyboardGroup();

    void                                   reapplyKeyboards();

    void                                   applyKeyboardConfig(Keyboard* keyboard, DeviceRuleConfig* config = nullptr);

    void                                   updateCaps();

    bool                                   handleKeybinding(xkb_keysym_t sym, uint32_t mods);

    void                                   processCursorMotion(uint32_t time);
    void                                   resetCursorMode();

    void                                   onNewInput(wlr_input_device* device);

    void                                   onCursorMotion(wlr_pointer_motion_event* event);
    void                                   onCursorMotionAbs(wlr_pointer_motion_absolute_event* event);
    void                                   onCursorButton(wlr_pointer_button_event* event);
    void                                   onCursorAxis(wlr_pointer_axis_event* event);

    void                                   onCursorFrame();

    void                                   onRequestCursor(wlr_seat_pointer_request_set_cursor_event* event);
    void                                   onPointerFocusChange(wlr_seat_pointer_focus_change_event* event);
    void                                   onRequestSetSelection(wlr_seat_request_set_selection_event* event);
};