#pragma once

#include "../../../include/Defines.hpp"
#include "../../listener/Listener.hpp"

class Monitor {
  public:
    Monitor(wlr_output* output);
    ~Monitor();

    wlr_output* m_wlrOutput;

    static void onFrame(void* owner, void* data);
    static void onRequestState(void* owner, void* data);
    static void onDestroy(void* owner, void* data);

  private:
    Listener m_frame;
    Listener m_requestState;
    Listener m_destroy;
};