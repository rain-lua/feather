#pragma once

#include "../../include/Defines.hpp"
#include "../listener/Listener.hpp"

class KeyboardGroup {
  public:
    KeyboardGroup();
    ~KeyboardGroup();

    wlr_keyboard_group* m_wlrGroup;
    wlr_keyboard*       m_wlrKeyboard;

    static void         onMods(void* owner, void* data);
    static void         onKey(void* owner, void* data);

  private:
    Listener m_modifiers;
    Listener m_key;
};