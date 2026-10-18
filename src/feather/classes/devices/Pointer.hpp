#pragma once

#include "../../../include/Defines.hpp"
#include "../../listener/Listener.hpp"

class Pointer {
  public:
    Pointer(wlr_input_device* device);
    ~Pointer();

    wlr_input_device* m_wlrDevice;

    static void       onDestroy(void* owner, void* data);

  private:
    Listener m_destroy;
};