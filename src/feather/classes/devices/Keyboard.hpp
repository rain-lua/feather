#pragma once

#include "../../../config/ConfigManager.hpp"
#include "../../../include/Defines.hpp"
#include "../../listener/Listener.hpp"

class Keyboard {
  public:
    Keyboard(wlr_input_device* device, DeviceRuleConfig* rule = nullptr);
    ~Keyboard();

    wlr_keyboard* m_wlrKeyboard;

    static void   onMods(void* owner, void* data);
    static void   onKey(void* owner, void* data);
    static void   onDestroy(void* owner, void* data);

  private:
    Listener m_modifiers;
    Listener m_key;
    Listener m_destroy;
};