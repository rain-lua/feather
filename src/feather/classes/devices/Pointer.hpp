#pragma once

#include "../../../include/Defines.hpp"
#include "../../listener/Listener.hpp"

class Pointer {
  public:
    Pointer(wlr_input_device* device) {
        init(device);
    };

    void              init(wlr_input_device* device);

    // ----------------------------------------------------

    std::string       m_name      = "";

    wlr_input_device* m_wlrDevice = nullptr;

    // ----------------------------------------------------

    static void       onDestroy(void* owner, void* data);

  private:
    Listener m_destroy;
};