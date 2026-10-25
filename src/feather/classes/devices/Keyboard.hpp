#pragma once

#include "../../../config/ConfigManager.hpp"
#include "../../../include/Defines.hpp"
#include "../../listener/Listener.hpp"

class Keyboard {
  public:
    Keyboard(wlr_input_device* device, DeviceRuleConfig* rule = nullptr, bool standalone = true) {
        init(device, rule, standalone);
    }

    void          init(wlr_input_device* device, DeviceRuleConfig* rule = nullptr, bool standalone = true);

    // ----------------------------------------------------

    wlr_keyboard* m_wlrKeyboard = nullptr;

    std::string   m_name        = "";

    std::string   m_rules       = "";
    std::string   m_model       = "";
    std::string   m_layout      = "";
    std::string   m_variant     = "";
    std::string   m_options     = "";

    int           m_repeatRate  = 0;
    int           m_repeatDelay = 0;

    bool          m_standalone  = true;

    // ----------------------------------------------------

    static void   onMods(void* owner, void* data);
    static void   onKey(void* owner, void* data);
    static void   onDestroy(void* owner, void* data);

  private:
    Listener m_modifiers;
    Listener m_key;
    Listener m_destroy;
};

class KeyboardGroup {
  public:
    KeyboardGroup();
    ~KeyboardGroup();

    // ----------------------------------------------------

    void                      add(wlr_keyboard* wlrKeyboard);
    void                      remove(wlr_keyboard* wlrKeyboard);

    // ----------------------------------------------------

    wlr_keyboard_group*        m_wlrGroup = nullptr;

    std::unique_ptr<Keyboard>  m_keyboard;
    std::vector<wlr_keyboard*> m_wlrKeyboards;
};